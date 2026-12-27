"""Puts files on the microSD card inside a badge, over USB: sdput.py PORT [FILE...]

    python3 sdput.py /dev/ttyACM0                 # everything in sd/: the videos
    python3 sdput.py /dev/ttyACM0 doom1.wad       # Doom's data

Speaks the firmware's F command (src/main.cpp). The board checks each file
after writing it, and keeps the old one if anything goes wrong. The LEDs are
off meanwhile. About 150 kB a second.
"""
import sys
import time
import zlib
from pathlib import Path

import serial

CHUNK = 4096  # PUT_CHUNK in src/main.cpp


def answer(port, seconds):
    """What the board says next about the file; it prints other lines too."""
    end = time.time() + seconds
    while time.time() < end:
        line = port.readline().decode(errors="replace").strip()
        if "put: " in line:
            line = line[line.index("put: ") + 5:]
            if line.startswith("FAILED"):
                sys.exit(line)
            return line
    sys.exit("the badge does not answer: is this firmware on it?")


def put(port, path):
    data, name = path.read_bytes(), path.name.lower()
    port.write(f"F{name} {len(data)} {zlib.crc32(data):x}\n".encode())
    assert answer(port, 20) == "go"
    started = time.time()
    for at in range(0, len(data), CHUNK):
        port.write(data[at:at + CHUNK])
        assert answer(port, 10) == "ok"
        print(f"\r{name} {100 * min(at + CHUNK, len(data)) // len(data)} %", end="", flush=True)
    print(f"\r{answer(port, 60)}, {len(data)} bytes in {time.time() - started:.0f} s")


if __name__ == "__main__":
    files = [Path(f) for f in sys.argv[2:]] or sorted((Path(__file__).resolve().parent.parent / "sd").glob("*.*"))
    board = serial.Serial()
    board.port, board.baudrate, board.timeout, board.write_timeout = sys.argv[1], 115200, 1, 10
    board.dtr = board.rts = False
    board.open()
    time.sleep(6)  # opening the port can restart the board
    board.reset_input_buffer()
    for file in files:
        put(board, file)
