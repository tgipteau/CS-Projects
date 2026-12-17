source = "abbababbaababababaabababbababaaaabababababbbaaabababab"


def multi_idx(buffer, target):
    # get all indexes of matching bits
    indexes = []
    start_idx = 0

    while True:
        try:
            idx = buffer.index(target, start_idx)
        except ValueError:
            return indexes
        indexes.append(idx)
        start_idx = idx + 1


def get_match_len(buffer, target):
    match_len = 0
    while buffer[match_len] == target[match_len]:
        match_len += 1
        if match_len >= len(buffer) or match_len >= len(target):
            break

    return match_len


class Triplet:
    def __init__(self):
        self.offset = 0
        self.len = 0
        self.next_bit = 0

    def __repr__(self):
        return f"C<{self.offset}, {self.len}, {self.next_bit}>"


source_len = len(source)
compressed_array = []
search_buffer = ""
cursor = 0

encoded_arr = []  # Class::triplet


while cursor < source_len:
    encode = Triplet()

    target_bit = source[cursor]
    print(f"{source[cursor:]=}")
    print(f"{search_buffer=}")
    print(f"{target_bit=}")

    # get matches for current target bit
    matches_idx = multi_idx(search_buffer, target_bit)
    print(f"{matches_idx=}")

    if len(matches_idx) == 0:
        encode.offset = 0
        encode.len = 0
        encode.next_bit = target_bit

        print(encode, "\n")

    else:
        # extend matches
        matches_lens = []
        for match_idx in matches_idx:
            matches_lens.append(
                get_match_len(search_buffer[match_idx:], source[cursor:])
            )
        print(f"{matches_lens=}")

        pattern_len = 0
        pattern_idx = 0
        for i in range(len(matches_idx)):
            if matches_lens[i] > pattern_len:
                pattern_len = matches_lens[i]
                pattern_idx = matches_idx[i]

        encode.offset = len(search_buffer) - pattern_idx
        encode.len = pattern_len
        if cursor < source_len - pattern_len:
            encode.next_bit = source[cursor + pattern_len]
        else:
            encode.next_bit = 0

    print(encode)
    print("\n")

    encoded_arr.append(encode)

    search_buffer += source[cursor : cursor + max(1, encode.len)]
    cursor += max(1, encode.len)

# end encode while

print(f"{len(encoded_arr)=}")
print(f"{len(source)=}")
