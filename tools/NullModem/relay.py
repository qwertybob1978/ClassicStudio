#!/usr/bin/env python3
"""A null-modem cable between two emulators on this PC: two TCP ports on 127.0.0.1 passed on to each other.

    python relay.py 6401 6402                 both emulators connect to the relay
    python relay.py 6401 connect:6402         the second emulator listens (WinUAE): the relay connects to it

Only the loopback address is used; no serial port of the PC is opened. See docs/serial-link.md."""
import socket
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
