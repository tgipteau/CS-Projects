import random
import sys

from tqdm import tqdm

WINDOW_SZ = 4096
MAX_MATCH_LEN = WINDOW_SZ


def multi_idx(search_window, source, target_bit):
    # get all indexes of matching bits
    indexes = []
    search_from = search_window.start_idx

    while True:
        try:
            idx = source.index(
                target_bit, search_from, search_window.start_idx + search_window.size
            )
        except ValueError:
            return indexes
        indexes.append(idx)
        search_from = idx + 1


def get_match_len(source, match_idx, cursor):
    match_len = 0
    while cursor + match_len < len(source) - 1 and match_len < MAX_MATCH_LEN:
        if source[match_idx + match_len] == source[cursor + match_len]:
            match_len += 1
        else:
            break

    return match_len


class Triplet:
    def __init__(self):
        self.offset = 0
        self.len = 0
        self.next_bit = 0

    def __repr__(self):
        return f"C<{self.offset}, {self.len}, {self.next_bit}>"


class SearchWindow:
    def __init__(self, source):
        self.source = source
        self.start_idx = 0
        self.size = 0

    def step(self, cursor):
        self.start_idx = max(0, cursor - WINDOW_SZ)
        self.size = cursor - self.start_idx

    def __repr__(self):
        return self.source[self.start_idx : self.start_idx + self.size]


def encode(source):
    search_window = SearchWindow(source)
    cursor = 0

    encoded_arr = []  # Class::triplet

    while cursor < len(source):
        encode = Triplet()

        target_bit = source[cursor]

        # get matches for current target bit
        matches_idx = multi_idx(search_window, source, target_bit)

        if len(matches_idx) == 0 or cursor + 1 == len(source):
            encode.offset = 0
            encode.len = 0
            encode.next_bit = target_bit

        else:
            # extend matches
            matches_lens = []
            for match_idx in matches_idx:
                matches_lens.append(get_match_len(source, match_idx, cursor))

            pattern_len = 0
            pattern_idx = 0
            for i in range(len(matches_idx) - 1, -1, -1):  # keep smallest offset
                if matches_lens[i] > pattern_len:
                    pattern_len = matches_lens[i]
                    pattern_idx = matches_idx[i]

            encode.offset = cursor - pattern_idx
            encode.len = pattern_len
            encode.next_bit = source[cursor + pattern_len]

        encoded_arr.append(encode)

        cursor += encode.len + 1
        search_window.step(cursor)

    # end encode while

    return encoded_arr


def decode(encoded_arr):

    decoded_arr = []
    for triplet in encoded_arr:
        if triplet.offset == 0 and triplet.len == 0:
            decoded_arr.append(triplet.next_bit)

        else:
            len_to_add = triplet.len
            while len_to_add > 0:
                decoded_arr.append(decoded_arr[-triplet.offset])
                len_to_add -= 1
            decoded_arr.append(triplet.next_bit)

    return bytes(decoded_arr)


def test():
    mean_comp_ratio = 0
    test_len = 3

    for _ in tqdm(range(test_len)):
        source = ""
        encoded = encode(source)
        decoded = decode(encoded)

        encoded_size = 9 * len(encoded)
        comp_ratio = encoded_size / len(source)
        mean_comp_ratio += comp_ratio

        if source != decoded:
            print("err")

    mean_comp_ratio /= test_len
    print("mean copression ratio : ", mean_comp_ratio)


if __name__ == "__main__":
    filename = sys.argv[1]
    fp = open(filename, "rb")
    source = fp.read()

    encoded_arr = encode(source)
    decoded_arr = decode(encoded_arr)

    # offset (4 bits) + len (4 bits) + next symbol (1 byte = 8 bits)
    TRIPLET_BITS = 4 + 4 + 8
    source_bits = len(source) * 8
    encoded_bits = len(encoded_arr) * TRIPLET_BITS

    print(f"{source_bits = }")
    print(f"{encoded_bits = }")
    print(f"ratio = {encoded_bits / source_bits:.3f}")

    if decoded_arr == source:
        print("No loss / OK.")
    else:
        print("ERROR")
