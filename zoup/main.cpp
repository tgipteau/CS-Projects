#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <utility>
#include <vector>

constexpr std::uint8_t VERSION = 1;
constexpr std::size_t HEADER_SIZE = 5; // ZOUP + Version = 5 bytes
constexpr int SW_SIZE = 4095;
constexpr int MAX_MATCH_SIZE = SW_SIZE;

class Triplet {
  public:
    int offset;
    int len;
    int next_byte;

    std::uint32_t pack() const {
        std::uint32_t p = (static_cast<std::uint32_t>(offset) << 20) |
                          (static_cast<std::uint32_t>(len) << 8) |
                          (static_cast<std::uint32_t>(next_byte));
        return p;
    }
};
Triplet unpack(std::uint32_t p) {
    Triplet t;
    t.offset = static_cast<int>((p & 0xfff00000) >> 20);
    t.len = static_cast<int>((p & 0x000fff00) >> 8);
    t.next_byte = static_cast<int>(p & 0x000000ff);

    return t;
}

void write_u32_be(std::vector<std::uint8_t> &out, std::uint32_t in) {

    out.push_back(static_cast<std::uint8_t>((in >> 24) & 0xff));
    out.push_back(static_cast<std::uint8_t>((in >> 16) & 0xff));
    out.push_back(static_cast<std::uint8_t>((in >> 8) & 0xff));
    out.push_back(static_cast<std::uint8_t>((in) & 0xff));
}

std::uint32_t read_u32_be(const std::vector<std::uint8_t> &in,
                          std::size_t &pos) {
    std::uint32_t out = static_cast<std::uint32_t>(in[pos + 0]) << 24 |
                        static_cast<std::uint32_t>(in[pos + 1]) << 16 |
                        static_cast<std::uint32_t>(in[pos + 2]) << 8 |
                        static_cast<std::uint32_t>(in[pos + 3]);
    return out;
}

class LZ77 {
  public:
    std::vector<std::uint8_t> source;
    std::vector<Triplet> encoding_triplets;
    int sw_idx = 0;
    int sw_size = 0;
    std::size_t cursor = 0;
    LZ77(std::vector<std::uint8_t> src) : source(std::move(src)) {}

    // step according to last encoding
    void step(int x) {
        cursor += x;
        sw_idx = std::max(0, (int)cursor - SW_SIZE);
        sw_size = cursor - sw_idx;
    }

    // return indexes of matching target bytes
    std::vector<int> multi_idx(std::uint8_t target_byte) {
        std::vector<int> indexes;

        for (int i = sw_idx; i < sw_idx + sw_size; ++i) {
            if (target_byte == source[i]) {
                indexes.push_back(i);
            }
        }
        return indexes;
    }

    std::size_t get_match_len(int match_idx) {

        std::size_t match_len = 0;
        for (; cursor + match_len < source.size() - 1 &&
               match_len < MAX_MATCH_SIZE;
             ++match_len) {

            if (source[match_idx + match_len] != source[cursor + match_len]) {
                return match_len;
            }
        }

        return match_len;
    }

    int encode() {

        while (cursor < source.size()) {
            std::uint8_t target_byte = source[cursor];
            Triplet triplet{0, 0, target_byte};

            std::vector<int> matches_idx = multi_idx(target_byte);

            if (matches_idx.size() == 0 || cursor + 1 == source.size()) {
                triplet.offset = 0;
                triplet.len = 0;
                triplet.next_byte = target_byte;
            } else {
                std::vector<std::size_t> matches_len;
                for (auto match_idx : matches_idx) {
                    matches_len.push_back(get_match_len(match_idx));
                }

                std::size_t pattern_len = 0;
                int pattern_idx = 0;

                for (int i = matches_len.size() - 1; i >= 0; --i) {
                    if (matches_len[i] > pattern_len) {
                        pattern_len = matches_len[i];
                        pattern_idx = matches_idx[i];
                    }
                }

                triplet.offset = cursor - pattern_idx;
                triplet.len = pattern_len;
                triplet.next_byte = source[cursor + pattern_len];
            }
            encoding_triplets.push_back(triplet);
            step(triplet.len + 1);
        }

        return 0;
    }
};

void write_zoup_file(const std::string &in_path, const std::string &out_path) {
    std::vector<std::uint8_t> out{'Z', 'O', 'U', 'P'};
    out.push_back(VERSION);
    // TODO add original size for checkup

    std::ifstream in_file(in_path, std::ios::binary);
    if (!in_file) {
        fprintf(stderr, "impossible d'ouvrir %s\n", in_path.c_str());
        exit(1);
    }

    std::vector<std::uint8_t> source_bytes(std::filesystem::file_size(in_path));
    in_file.read(reinterpret_cast<char *>(source_bytes.data()),
                 source_bytes.size());

    LZ77 lz(std::move(source_bytes));
    lz.encode();

    for (auto t : lz.encoding_triplets) {
        write_u32_be(out, t.pack());
    }

    std::ofstream out_file(out_path, std::ios::binary);
    out_file.write(reinterpret_cast<const char *>(out.data()),
                   static_cast<std::streamsize>(out.size()));
}

void read_zoup_file(const std::string &in_path, const std::string &out_path) {
    std::ifstream in_file(in_path, std::ios::binary);
    if (!in_file) {
        fprintf(stderr, "impossible d'ouvrir %s\n", in_path.c_str());
        exit(1);
    }

    std::vector<std::uint8_t> source_bytes(std::filesystem::file_size(in_path));
    in_file.read(reinterpret_cast<char *>(source_bytes.data()),
                 static_cast<std::streamsize>(source_bytes.size()));

    std::vector<Triplet> trip_vec;

    for (std::size_t pos = HEADER_SIZE; pos < source_bytes.size(); pos += 4) {
        // TODO better iteration ? while pos < source_bytes.size() ?
        trip_vec.push_back(unpack(read_u32_be(source_bytes, pos)));
    }

    std::vector<std::uint8_t> decoded_array;
    for (auto t : trip_vec) {
        if (t.offset == 0 && t.len == 0) {
            decoded_array.push_back(t.next_byte);
        } else {
            int tmp_len = t.len;
            while (tmp_len > 0) {
                decoded_array.push_back(
                    decoded_array[decoded_array.size() - t.offset]);
                --tmp_len;
            }
            decoded_array.push_back(t.next_byte);
        }
    }

    std::ofstream out_file(out_path, std::ios::binary);
    out_file.write(reinterpret_cast<const char *>(decoded_array.data()),
                   static_cast<std::streamsize>(decoded_array.size()));
}

int main(int argc, char *argv[]) {

    if (argc < 4) {
        fprintf(stderr, "usage: %s <-c | -d> in_path out_path\n", argv[0]);
        return 1;
    }

    std::string cmd = argv[1];
    std::string in_path(std::move(argv[2]));
    std::string out_path(std::move(argv[3]));

    if (cmd == "-c") {
        // compress file
        write_zoup_file(in_path, out_path);
        return 0;
    }

    else if (cmd == "-d") {
        // decompress .zoup file
        read_zoup_file(in_path, out_path);
        return 0;
    }

    return 0;
}
