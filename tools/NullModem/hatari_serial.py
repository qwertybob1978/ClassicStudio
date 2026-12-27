#!/usr/bin/env python3
"""Runs a Linux Hatari with the Atari ST's serial port on this program's standard input and output.

    python3 hatari_serial.py <hatari> [Hatari options...]

Hatari for Windows cannot receive serial input, so two-machine games on an emulated ST need the Linux Hatari (on
Windows: inside WSL). Hatari's --rs232-in and --rs232-out are two named pipes in a temporary folder; bytes arriving on
standard input go to the ST, bytes the ST sends come out of standard output. Hatari's own messages go to stderr.
End of standard input stops Hatari. No serial port of the PC is opened. See docs/serial-link.md."""
import os
import select
import shutil
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    folder = tempfile.mkdtemp(prefix="st-serial-")
    to_st = os.path.join(folder, "to-st")
    from_st = os.path.join(folder, "from-st")
    os.mkfifo(to_st)
    os.mkfifo(from_st)
    # Opened for reading and writing, so neither this program nor Hatari ever blocks on opening a pipe.
    writer = os.open(to_st, os.O_RDWR)
    reader = os.open(from_st, os.O_RDWR)
    environment = dict(os.environ, HOME=folder)
    environment.setdefault("SDL_VIDEODRIVER", "dummy")
    environment.setdefault("SDL_AUDIODRIVER", "dummy")
    hatari = subprocess.Popen([sys.argv[1], "--rs232-in", to_st, "--rs232-out", from_st] + sys.argv[2:],
                              stdin=subprocess.DEVNULL, stdout=sys.stderr, env=environment)
    try:
        while hatari.poll() is None:
            ready, _, _ = select.select([0, reader], [], [], 0.2)
            if 0 in ready:
                data = os.read(0, 256)
                if not data:
                    break
                os.write(writer, data)
            if reader in ready:
                os.write(1, os.read(reader, 256))
    except (BrokenPipeError, KeyboardInterrupt):
        pass
    finally:
        hatari.kill()
        hatari.wait()
        shutil.rmtree(folder, ignore_errors=True)


if __name__ == "__main__":
    main()
