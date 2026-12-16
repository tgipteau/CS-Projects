source = "0010101000101001010111101011010110100101101010100"


def multi_idx(buffer, target):
    # get all indexes of matching bits
    indexes = [0]

    while True:
        try:
            indexes.append(buffer.index(str(target), indexes[-1]))
        except ValueError:
            return indexes


class triplet:
    def __init__(self):
        self.offset = 0
        self.len = 0
        self.next_bit = 0


source_len = len(source)
compressed_array = []
search_buffer = "010010101000101"
lookah_idx = 0


target_bit = source[lookah_idx]
print(target_bit)

# get matches for current target bit
matches = multi_idx(search_buffer, target_bit)
print(matches)
match_len = 0
while len(matches) > 1:
    for i, match in enumerate(matches):
        if search_buffer[match + i] != source[lookah_idx + i] and len(matches) > 0:
            matches.pop(i)
    print(matches)
