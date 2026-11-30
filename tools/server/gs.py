#!/usr/bin/env python3
"""
runs a ghidra script through a running ghidra_server.py: gs.py <Script.java> [args...]
    gs.py --ping | --stop
the socket comes from --socket or GHIDRA_SOCKET. stdlib only, runs on any python 3.
"""
import json
import os
import socket
import sys


def main():
    argv = sys.argv[1:]
    sock = os.environ.get("GHIDRA_SOCKET")
    if argv[:1] == ["--socket"]:
        sock, argv = argv[1], argv[2:]
    if not argv:
        sys.exit(__doc__.strip())
    if not sock:
        sys.exit("no socket: pass --socket or set GHIDRA_SOCKET")
    if argv[0] in ("--ping", "--stop"):
        req = {"cmd": argv[0][2:]}
    else:
        req = {"cmd": "run", "script": argv[0], "args": argv[1:]}
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        s.connect(sock)
    except OSError as e:
        sys.exit(f"cannot reach the ghidra server at {sock}: {e}")
    s.sendall((json.dumps(req) + "\n").encode())
    data = b""
    while not data.endswith(b"\n"):
        chunk = s.recv(1 << 20)
        if not chunk:
            break
        data += chunk
    resp = json.loads(data)
    sys.stdout.write(resp.get("out", ""))
    sys.stderr.write(resp.get("err", ""))
    sys.exit(resp.get("code", 1))


if __name__ == "__main__":
    main()
