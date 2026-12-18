
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

constexpr int SW_SIZE = 4096;
constexpr int MAX_MATCH_SIZE = SW_SIZE;

class Triplet {
  public:
    int offset;
    int len;
    int next_byte;
    void print_triplet() { printf("C<%d, %d, %d>\n", offset, len, next_byte); }
};

class LZ77 {
  public:
    std::vector<std::uint8_t> source;
    int sw_idx;
    int size;
    int cursor;
    LZ77(std::vector<std::uint8_t> src) {
        sw_idx = 0;
        size = 0;
        cursor = 0;
        source = src;
    }
    void step() {
        sw_idx += std::max(0, cursor);
        size = cursor - sw_idx;
    }
};

std::vector<int> multi_idx(LZ77 lz, std::uint8_t target_byte) {
    std::vector<int> indexes;

    for (int i = lz.sw_idx; i < lz.sw_idx + lz.size; ++i) {
        if (target_byte == lz.source[i]) {
            indexes.push_back(i);
        }
    }
    return indexes;
}

int get_match_len(LZ77 lz, int match_idx) {
    int match_len = 0;
    for (int match_len = 0;
         lz.cursor + match_len < lz.source.size() && match_len < MAX_MATCH_SIZE;
         ++match_len) {

        if (lz.source[match_idx + match_len] !=
            lz.source[lz.cursor + match_len]) {
            return match_len;
        }
    }

    return -1;
}

std::vector<std::uint8_t> encode(LZ77 lz) {

    std::vector<std::uint8_t> encoded_array;
    while (lz.cursor < lz.source.size()) {
        Triplet triplet;
        std::uint8_t target_byte = lz.source[lz.cursor];

        std::vector<int> matches_idx = multi_idx(lz, target_byte);

        if (matches_idx.size() == 0 || lz.cursor + 1 == lz.source.size()) {
            triplet.offset = 0;
            triplet.len = 0;
            triplet.next_byte = target_byte;
        } else {
            std::vector<int> matches_len;
            for (auto match_idx : matches_idx) {
                matches_len.push_back(get_match_len(lz, int match_idx));
            }
        }
    }
}

int int main(int argc, char *argv[]) {
    // Get source from file

    LZ77 lz(std::vector<std::uint8_t>);

    return 0;
}
