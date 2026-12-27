#!/usr/bin/env python3
"""A null-modem cable between two emulators on this PC: two TCP ports on 127.0.0.1 passed on to each other.

    python relay.py 6401 6402                 both emulators connect to the relay
    python relay.py 6401 connect:6402         the second emulator listens (WinUAE, AppleWin): the relay connects
    python relay.py 6401 "exec:wsl.exe --exec python3 /mnt/.../hatari_serial.py /usr/bin/hatari ..."
                                              the second end is a program's standard input and output

Only the loopback address is used; no serial port of the PC is opened. See docs/serial-link.md."""
import shlex
import socket
import subprocess
import sys
import threading
import time

HOST = "127.0.0.1"


def accept(port):
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, port))
    server.listen(1)
    client, _ = server.accept()
    server.close()
    return client


def connect(port):
    while True:
        try:
            return socket.create_connection((HOST, port), timeout=None)
        except OSError:
            time.sleep(0.5)


class Program:
    """A program's standard input and output, used like a socket."""

    def __init__(self, command):
        arguments = [word.strip('"') for word in shlex.split(command, posix=False)]
        self.process = subprocess.Popen(arguments, stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)

    def recv(self, size):
        return self.process.stdout.read(size)

    def sendall(self, data):
        self.process.stdin.write(data)

    def shutdown(self, _how):
        try:
            self.process.stdin.close()  # end of input stops the program
        except OSError:
            pass


def pump(source, target):
    try:
        while data := source.recv(256):
            target.sendall(data)
    except OSError:
        pass
    for end in (source, target):
        try:
            end.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    ends = [None, None]

    def open_end(index, spec):
        if spec.startswith("exec:"):
            ends[index] = Program(spec[5:])
        else:
            ends[index] = connect(int(spec[8:])) if spec.startswith("connect:") else accept(int(spec))

    openers = [threading.Thread(target=open_end, args=(i, spec), daemon=True) for i, spec in enumerate(sys.argv[1:])]
    for thread in openers:
        thread.start()
    for thread in openers:
        thread.join()
    print("linked", flush=True)
    other = threading.Thread(target=pump, args=(ends[1], ends[0]), daemon=True)
    other.start()
    pump(ends[0], ends[1])
    other.join()


if __name__ == "__main__":
    main()
