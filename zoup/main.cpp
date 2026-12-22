#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <ios>
#include <string>
#include <utility>
#include <vector>

constexpr int SW_SIZE = 4096;
constexpr int MAX_MATCH_SIZE = SW_SIZE;

class Triplet {
  public:
    int offset;
    int len;
    int next_byte;

    std::uint32_t pack() {
        std::uint32_t p = (static_cast<std::uint32_t>(offset) << 20) |
                          (static_cast<std::uint32_t>(len) << 8) |
                          (static_cast<std::uint32_t>(next_byte));
        return p;
    }
};

Triplet unpack(std::uint32_t *p) {
    Triplet t;
    t.offset = static_cast<int>((*p & 0xfff00000) >> 20);
    t.len = static_cast<int>((*p & 0x000fff00) >> 8);
    t.next_byte = static_cast<int>(*p & 0x000000ff);

    return t;
}

class LZ77 {
  public:
    std::vector<std::uint8_t> source;
    std::vector<Triplet> encoding_triplets;
    std::vector<std::uint8_t> decoded_array;
    int sw_idx = 0;
    int size = 0;
    std::size_t cursor = 0;
    LZ77(std::vector<std::uint8_t> src) : source(std::move(src)) {}

    // step according to last encoding
    void step(int x) {
        cursor += x;
        sw_idx = std::max(0, (int)cursor - SW_SIZE);
        size = cursor - sw_idx;
    }

    // return indexes of matching target bytes
    std::vector<int> multi_idx(std::uint8_t target_byte) {
        std::vector<int> indexes;

        for (int i = sw_idx; i < sw_idx + size; ++i) {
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

    int decode() {

        for (auto triplet : encoding_triplets) {
            if (triplet.offset == 0 && triplet.len == 0) {
                decoded_array.push_back(triplet.next_byte);
            } else {
                int tmp_len = triplet.len;
                while (tmp_len > 0) {
                    decoded_array.push_back(
                        decoded_array[decoded_array.size() - triplet.offset]);
                    --tmp_len;
                }
                decoded_array.push_back(triplet.next_byte);
            }
        }
        return 0;
    }
};

int main(int argc, char *argv[]) {

    Triplet t{5, 3, 0x61};
    std::uint32_t v = t.pack();
    printf("%08X\n", v);

    Triplet t2;
    t2 = unpack(&v);
    printf("unpacked: %d, %d, 0x%x", t2.offset, t2.len, t2.next_byte);
    // Get source from file
    //
    // if (argc < 2) {
    //     fprintf(stderr, "usage: %s <fichier>\n", argv[0]);
    //     return 1;
    // }
    // std::string path = argv[1];
    //
    // std::ifstream file(path, std::ios::binary);
    // if (!file) {
    //     fprintf(stderr, "impossible d'ouvrir %s\n", path.c_str());
    //     return 1;
    // }
    //
    // std::vector<std::uint8_t> source_bytes(std::filesystem::file_size(path));
    // file.read(reinterpret_cast<char *>(source_bytes.data()),
    //           source_bytes.size());

    // LZ77 lz(std::move(source_bytes));
    // lz.encode();
    // lz.decode();
    //
    // if (lz.source != lz.decoded_array) {
    //     printf("error\n");
    //     return (1);
    // }
    //
    // printf("Clean encode to decode.\n");
    //
    //

    return 0;
}
