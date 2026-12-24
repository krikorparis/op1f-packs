"""layerfile.py (v0.40): illusions' layer files for the preset tools.
A layer file is an 8-bit unsigned mono WAV at 1,000,000 / sample time Hz (the sample time 30..99 us gives back its own
rate exactly), the codes as illusions plays them; illusions.cpp's wav_head writes the same 44-byte header (and a pad byte
of 128 after an odd number of codes). read_layer also reads an old ILM1 file (16-byte header), only to convert it."""
import struct


def wav_bytes(st, codes):
    codes = bytes(codes); n = len(codes); pad = n & 1; rate = 1000000 // st
    return (b"RIFF" + struct.pack("<I", 36 + n + pad) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate, 1, 8)
            + b"data" + struct.pack("<I", n) + codes + (b"\x80" if pad else b""))


def write_wav(path, st, codes):
    open(path, "wb").write(wav_bytes(st, codes))


def read_layer(path):
    """(frames, st, codes as stored) of a layer WAV (or an old ILM1 file, its stereo folded as illusions.cpp folds it)."""
    b = open(path, "rb").read()
    if b[:4] == b"RIFF":
        if b[8:16] != b"WAVEfmt " or struct.unpack_from("<IHH", b, 16) != (16, 1, 1) or struct.unpack_from("<H", b, 34)[0] != 8 or b[36:40] != b"data":
            raise ValueError("%s is not an illusions layer WAV" % path)
        rate, n = struct.unpack_from("<I", b, 24)[0], struct.unpack_from("<I", b, 40)[0]
        st = next((t for t in range(30, 100) if 1000000 // t == rate), None)
        if st is None or 44 + n > len(b):
            raise ValueError("%s: rate %d or length not an illusions layer's" % (path, rate))
        return n, st, bytes(b[44:44 + n])
    if b[:4] == b"ILM1":
        frames, stereo, st = struct.unpack_from("<I", b, 4)[0], b[8], b[9]
        n = frames * (2 if stereo else 1)
        codes = b[16:16 + n]
        if stereo:
            codes = bytes((codes[2 * i] + codes[2 * i + 1] + 1) >> 1 for i in range(frames))
        return frames, st, bytes(codes)
    raise ValueError("%s is neither a layer WAV nor an old ILM1 file" % path)
