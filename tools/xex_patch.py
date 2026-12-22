#!/usr/bin/env python3
"""
applies a title update delta patch (default.xexp) to default.xex and writes an unencrypted, uncompressed xex that
ghidra's XEXLoaderWV can load. needs the openssl command for aes.

usage: tools/xex_patch.py <default.xex> <default.xexp> <out xex>
       tools/xex_patch.py <default.xex> - <out xex>      (no patch, just decrypt and decompress)
"""
import hashlib
import struct
import subprocess
import sys

RETAIL_KEY = bytes.fromhex("20B185A59D28FDC340583FBB0896BF91")

KEY_FILE_FORMAT = 0x000003FF
KEY_DELTA_PATCH = 0x000005FF


def be32(data, offset):
    return struct.unpack_from(">I", data, offset)[0]


def be16(data, offset):
    return struct.unpack_from(">H", data, offset)[0]


def aes(mode, key, data):
    whole = len(data) & ~15
    args = ["openssl", "enc", "-d", f"-aes-128-{mode}", "-K", key.hex(), "-nopad"]
    if mode == "cbc":
        args += ["-iv", "00" * 16]
    out = subprocess.run(args, input=data[:whole], capture_output=True, check=True).stdout
    return out + data[whole:]


class Xex:
    def __init__(self, data):
        if data[:4] != b"XEX2":
            sys.exit("error: not an XEX2 file")
        self.data = data
        self.header_size = be32(data, 0x8)
        self.security = be32(data, 0x10)
        self.opt = {}
        for i in range(be32(data, 0x14)):
            self.opt[be32(data, 0x18 + i * 8)] = be32(data, 0x1C + i * 8)

    def opt_data(self, key):
        value = self.opt[key]
        if key & 0xFF == 0xFF:
            return value, self.data[value:value + be32(self.data, value)]
        return value, self.data[value:value + (key & 0xFF) * 4]

    def image_size(self):
        return be32(self.data, self.security + 0x4)

    def file_key(self):
        return self.data[self.security + 0x150:self.security + 0x160]

    def session_key(self):
        return aes("ecb", RETAIL_KEY, self.file_key())

    def file_format(self):
        _, info = self.opt_data(KEY_FILE_FORMAT)
        return info

    def payload(self, key=None):
        """the data after the headers, decrypted with the session key (or the given key) if needed."""
        info = self.file_format()
        body = self.data[self.header_size:]
        if be16(info, 4) == 1:
            body = aes("cbc", key or self.session_key(), body)
        return info, body


def block_chain(info, body):
    """walks the hashed block chain of normal and delta compression, yielding each block's contents."""
    block_size = be32(info, 0xC)
    digest = info[0x10:0x24]
    offset = 0
    while block_size:
        block = body[offset:offset + block_size]
        if hashlib.sha1(block).digest() != digest:
            sys.exit(f"error: block at {offset:#x} fails its sha1 (wrong key or corrupt data)")
        yield block[24:]
        offset += block_size
        block_size = be32(block, 0)
        digest = block[4:24]


def window_bits(window_size):
    return window_size.bit_length() - 1


def decompress(xex):
    info, body = xex.payload()
    compression = be16(info, 6)
    size = xex.image_size()
    if compression == 0:
        return bytearray(body[:size].ljust(size, b"\0"))
    if compression == 1:
        image = bytearray()
        offset = 0
        for i in range(8, len(info), 8):
            data_size, zero_size = be32(info, i), be32(info, i + 4)
            image += body[offset:offset + data_size] + bytes(zero_size)
            offset += data_size
        return image.ljust(size, b"\0")
    if compression != 2:
        sys.exit(f"error: compression type {compression} not handled")
    stream = bytearray()
    for block in block_chain(info, body):
        p = 0
        while True:
            chunk = be16(block, p)
            p += 2
            if not chunk:
                break
            stream += block[p:p + chunk]
            p += chunk
    return bytearray(Lzx(window_bits(be32(info, 8))).decompress(bytes(stream), size))


def apply_delta(patches, length, window_size, dest):
    """applies a run of delta patch records to dest in place. returns the bytes consumed."""
    p = 0
    while p + 12 <= length:
        old_addr, new_addr = be32(patches, p), be32(patches, p + 4)
        uncompressed, compressed = be16(patches, p + 8), be16(patches, p + 10)
        if not (old_addr or new_addr or uncompressed or compressed):
            break
        if len(dest) < new_addr + uncompressed:
            dest.extend(bytes(new_addr + uncompressed - len(dest)))
        if compressed == 0:
            dest[new_addr:new_addr + uncompressed] = bytes(uncompressed)
            p += 12
        elif compressed == 1:
            dest[new_addr:new_addr + uncompressed] = dest[old_addr:old_addr + uncompressed]
            p += 12
        else:
            reference = bytes(dest[old_addr:old_addr + uncompressed])
            data = patches[p + 12:p + 12 + compressed]
            dest[new_addr:new_addr + uncompressed] = Lzx(window_bits(window_size), reference).decompress(data, uncompressed)
            p += 12 + compressed
    return p


def patch(base, xexp):
    image = decompress(base)
    descriptor_at, descriptor = xexp.opt_data(KEY_DELTA_PATCH)
    target_headers = be32(descriptor, 0x30)
    headers_source_offset, headers_source_size = be32(descriptor, 0x34), be32(descriptor, 0x38)
    headers_target_offset = be32(descriptor, 0x3C)
    image_source_offset, image_source_size = be32(descriptor, 0x40), be32(descriptor, 0x44)
    image_target_offset = be32(descriptor, 0x48)
    patch_info = xexp.file_format()
    window_size = be32(patch_info, 8)

    # headers
    header = bytearray(base.data[:base.header_size])
    header_target = headers_target_offset + headers_source_size or target_headers
    if header_target > len(header):
        header.extend(bytes(header_target - len(header)))
    if headers_source_offset:
        header[headers_target_offset:headers_target_offset + headers_source_size] = \
            header[headers_source_offset:headers_source_offset + headers_source_size]
    if header_target < len(header):
        header[header_target:] = bytes(len(header) - header_target)
    compressed = be16(descriptor, 0x4C + 10)
    apply_delta(descriptor[0x4C:], compressed + 12, window_size, header)
    del header[header_target:]
    patched = Xex(bytes(header) + bytes(16))

    # image
    image_target = image_target_offset + image_source_size or patched.image_size()
    if image_target > len(image):
        image.extend(bytes(image_target - len(image)))
    if image_source_offset:
        image[image_target_offset:image_target_offset + image_source_size] = \
            image[image_source_offset:image_source_offset + image_source_size]
    # a patch's data key is its file key decrypted with the patched target's session key
    _, body = xexp.payload(aes("ecb", patched.session_key(), xexp.file_key()))
    for block in block_chain(patch_info, body):
        apply_delta(block, len(block), window_size, image)
    size = patched.image_size()
    if len(image) < size:
        image.extend(bytes(size - len(image)))
    del image[size:]
    return header, image


def write_plain(path, header, image):
    """writes the header with the file format info changed to no encryption and one basic compression block."""
    header = bytearray(header)
    xex = Xex(bytes(header) + bytes(16))
    at = xex.opt[KEY_FILE_FORMAT]
    struct.pack_into(">IHHII", header, at, 16, 0, 1, len(image), 0)
    struct.pack_into(">I", header, 0x8, len(header))
    with open(path, "wb") as f:
        f.write(header)
        f.write(image)


class Lzx:
    """lzx decoder (the variant used by xex compression and xexp delta patches), with optional reference data
    preloaded at the end of the window."""

    def __init__(self, window_bits, reference=None):
        self.window_size = 1 << window_bits
        self.window = bytearray(self.window_size)
        if reference:
            reference = reference[-self.window_size:]
            self.window[self.window_size - len(reference):] = reference
        slots = {15: 30, 16: 32, 17: 34, 18: 36, 19: 38, 20: 42, 21: 50}
        if window_bits not in slots:
            sys.exit(f"error: lzx window of {window_bits} bits not handled")
        self.main_elements = 256 + slots[window_bits] * 8
        self.extra_bits = []
        j = 0
        for i in range(0, 52, 2):
            self.extra_bits += [j, j]
            if i != 0 and j < 17:
                j += 1
        self.position_base = []
        j = 0
        for i in range(51):
            self.position_base.append(j)
            j += 1 << self.extra_bits[i]

    # bit input: 16-bit little-endian words, most significant bit first

    def ensure(self, n):
        while self.bits_left < n:
            p = self.pos
            word = self.input[p] | self.input[p + 1] << 8 if p + 1 < len(self.input) else 0
            self.pos = p + 2
            self.bit_buffer = (self.bit_buffer << 16) | word
            self.bits_left += 16

    def read(self, n):
        if n == 0:
            return 0
        self.ensure(n)
        self.bits_left -= n
        value = self.bit_buffer >> self.bits_left
        self.bit_buffer &= (1 << self.bits_left) - 1
        return value

    def make_table(self, lengths):
        table = [-1] * 1024
        counts = [0] * 17
        for length in lengths:
            counts[length] += 1
        counts[0] = 0
        first_code = [0] * 17
        first_index = [0] * 17
        code = index = 0
        for length in range(1, 17):
            code = (code + counts[length - 1]) << 1 if length > 1 else 0
            first_code[length] = code
            first_index[length] = index
            index += counts[length]
        symbols = sorted((length, symbol) for symbol, length in enumerate(lengths) if length)
        ordered = [symbol for _, symbol in symbols]
        next_code = first_code[:]
        for length, symbol in symbols:
            code = next_code[length]
            next_code[length] += 1
            if length <= 10:
                start = code << (10 - length)
                entry = symbol << 5 | length
                for k in range(start, start + (1 << (10 - length))):
                    table[k] = entry
        return table, counts, first_code, first_index, ordered

    def decode(self, tree):
        table, counts, first_code, first_index, ordered = tree
        self.ensure(16)
        peek = self.bit_buffer >> (self.bits_left - 16)
        entry = table[peek >> 6]
        if entry >= 0:
            length = entry & 31
            symbol = entry >> 5
        else:
            for length in range(11, 17):
                code = peek >> (16 - length)
                delta = code - first_code[length]
                if 0 <= delta < counts[length]:
                    symbol = ordered[first_index[length] + delta]
                    break
            else:
                raise ValueError("lzx: bad huffman code")
        self.bits_left -= length
        self.bit_buffer &= (1 << self.bits_left) - 1
        return symbol

    def read_lengths(self, lengths, first, last):
        pretree = self.make_table([self.read(4) for _ in range(20)])
        x = first
        while x < last:
            z = self.decode(pretree)
            if z == 17:
                run = self.read(4) + 4
                lengths[x:x + run] = [0] * run
                x += run
            elif z == 18:
                run = self.read(5) + 20
                lengths[x:x + run] = [0] * run
                x += run
            elif z == 19:
                run = self.read(1) + 4
                z = self.decode(pretree)
                value = (lengths[x] - z) % 17
                lengths[x:x + run] = [value] * run
                x += run
            else:
                lengths[x] = (lengths[x] - z) % 17
                x += 1

    def decompress(self, data, out_length):
        self.input = data
        self.pos = 0
        self.bit_buffer = 0
        self.bits_left = 0
        window = self.window
        wsize = self.window_size
        wmask = wsize - 1
        main_lengths = [0] * self.main_elements
        length_lengths = [0] * 249
        r0 = r1 = r2 = 1
        if self.read(1):
            raise ValueError("lzx: intel e8 translation is not handled")
        out = bytearray()
        posn = 0
        block_remaining = 0
        block_type = 0
        frame_start = 0
        while len(out) < out_length:
            frame_size = min(32768, out_length - len(out))
            frame_end = posn + frame_size
            while posn < frame_end:
                if block_remaining == 0:
                    if block_type == 3 and block_length & 1:
                        self.pos += 1
                    block_type = self.read(3)
                    block_length = block_remaining = (self.read(16) << 8) | self.read(8)
                    if block_type == 2:
                        aligned = self.make_table([self.read(3) for _ in range(8)])
                    if block_type in (1, 2):
                        self.read_lengths(main_lengths, 0, 256)
                        self.read_lengths(main_lengths, 256, self.main_elements)
                        main = self.make_table(main_lengths)
                        self.read_lengths(length_lengths, 0, 249)
                        lengths = self.make_table(length_lengths)
                    elif block_type == 3:
                        self.ensure(16)
                        if self.bits_left > 16:
                            self.pos -= 2
                        self.bits_left = 0
                        self.bit_buffer = 0
                        r0, r1, r2 = struct.unpack_from("<III", self.input, self.pos)
                        self.pos += 12
                    else:
                        raise ValueError(f"lzx: bad block type {block_type}")
                run = min(block_remaining, frame_end - posn)
                if block_type == 3:
                    window[posn & wmask:(posn & wmask) + run] = self.input[self.pos:self.pos + run]
                    self.pos += run
                    posn += run
                    block_remaining -= run
                    continue
                end = posn + run
                while posn < end:
                    symbol = self.decode(main)
                    if symbol < 256:
                        window[posn & wmask] = symbol
                        posn += 1
                        continue
                    symbol -= 256
                    match_length = symbol & 7
                    if match_length == 7:
                        match_length += self.decode(lengths)
                    match_length += 2
                    slot = symbol >> 3
                    if slot > 2:
                        extra = self.extra_bits[slot]
                        offset = self.position_base[slot] - 2
                        if block_type == 2 and extra >= 3:
                            if extra > 3:
                                offset += self.read(extra - 3) << 3
                            offset += self.decode(aligned)
                        elif extra:
                            offset += self.read(extra)
                        else:
                            offset = 1
                        r2, r1, r0 = r1, r0, offset
                    elif slot == 0:
                        offset = r0
                    elif slot == 1:
                        offset = r1
                        r1, r0 = r0, offset
                    else:
                        offset = r2
                        r2, r0 = r0, offset
                    src = (posn - offset) & wmask
                    dst = posn & wmask
                    if offset >= match_length and src + match_length <= wsize and dst + match_length <= wsize:
                        window[dst:dst + match_length] = window[src:src + match_length]
                    else:
                        for k in range(match_length):
                            window[(dst + k) & wmask] = window[(src + k) & wmask]
                    posn += match_length
                # a match may run past the block end into the next block's budget, but never past the frame
                block_remaining -= run + (posn - end)
                if block_remaining < 0 or posn > frame_end:
                    raise ValueError("lzx: match runs past its block or frame")
            start = frame_start & wmask
            out += window[start:start + frame_size]
            frame_start += frame_size
            if self.bits_left & 15:
                self.read(self.bits_left & 15)
        return bytes(out[:out_length])


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    base = Xex(open(sys.argv[1], "rb").read())
    if sys.argv[2] == "-":
        header, image = bytearray(base.data[:base.header_size]), decompress(base)
    else:
        header, image = patch(base, Xex(open(sys.argv[2], "rb").read()))
    if image[:2] != b"MZ":
        sys.exit("error: the image does not start with a PE header")
    write_plain(sys.argv[3], header, image)
    print(f"wrote {sys.argv[3]}: {len(header):#x} header bytes, {len(image):#x} image bytes")


if __name__ == "__main__":
    main()
