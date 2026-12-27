"""The coder for src/effects/video.h: frames of palette colours to the codes the badge
plays, and the file that holds them (sd/<name>.vid, for the microSD card). host/badapple_art.py and
host/doomdemo_record.py use it; run alone, it checks itself:

    python3 video.py
"""
import struct
from pathlib import Path

import numpy as np

W, H = 64, 40
N = W * H


def code_frame(prev, cur):
    """The codes for frame cur (N colours below 128) after frame prev (None for a keyframe)."""
    out = bytearray()
    i, last = 0, -1
    while i < N:
        same = 0
        if prev is not None:
            while i + same < N and same < 64 and cur[i + same] == prev[i + same]:
                same += 1
        if same >= 2 or (same == 1 and cur[i] != last):
            out.append(0x80 | same - 1)
            i += same
        elif cur[i] == last:
            run = 0
            while i + run < N and run < 64 and cur[i + run] == last:
                run += 1
            out.append(0xC0 | run - 1)
            i += run
        else:
            out.append(cur[i])
            last = cur[i]
            i += 1
    return out


def code(frames, key):
    """(data, keys) for frames, an array of shape (count, N): every key-th frame a keyframe."""
    data, keys, prev = bytearray(), [], None
    for n, frame in enumerate(frames):
        cur = bytes(frame)
        assert len(cur) == N and max(cur) < 128
        if n % key == 0:
            keys.append(len(data))
            prev = None
        data += code_frame(prev, cur)
        prev = cur
    return bytes(data), keys


def decode(data, count):
    """The frames back from data, as src/effects/video.h decodes them."""
    pix, frames, s = bytearray(N), [], 0
    for _ in range(count):
        i = last = 0
        while i < N:
            c = data[s]
            s += 1
            n = min((c & 63) + 1, N - i)
            if c < 0x80:
                pix[i], last, i = c, c, i + 1
            elif c < 0xC0:
                i += n
            else:
                pix[i:i + n] = bytes([last]) * n
                i += n
        frames.append(bytes(pix))
    return frames


def write_video(path, palette, frames, key, fps):
    """The file src/effects/video.h plays: the palette (LED levels) and the frames coded. Returns the bytes of codes."""
    data, keys = code(frames, key)
    colours = bytes(int(v) for colour in palette for v in colour)
    head = struct.pack("<4sBBBBII", b"BVID", 1, len(palette), fps, key, len(frames), len(data))
    Path(path).write_bytes(head + colours + bytes(-len(colours) % 4) + struct.pack(f"<{len(keys)}I", *keys) + data)
    return len(data)


if __name__ == "__main__":
    # Random blobs that move and flicker: the codes decode to the frames, keyframes stand alone.
    rng = np.random.default_rng(1)
    frames = np.zeros((40, N), np.uint8)
    for n in range(1, 40):
        frames[n] = frames[n - 1]
        a = rng.integers(0, N - 300)
        frames[n, a:a + rng.integers(1, 300)] = rng.integers(0, 128)
        frames[n, rng.integers(0, N, 20)] = rng.integers(0, 128, 20)
    data, keys = code(frames, 7)
    assert decode(data, 40) == [bytes(f) for f in frames]
    assert decode(data[keys[3]:], 1)[0] == bytes(frames[21])
    print("video.py ok:", len(data), "bytes for", frames.nbytes)
