#!/usr/bin/env python3
"""
keeps a ghidra program open and runs ghidra scripts against it on request, so each query skips the jvm start and
project load of analyzeHeadless. clients talk to it over a unix socket (see gs.py).

    ghidra_server.py <project dir> <project name> <program> --scripts <dir> [--scripts <dir>...] [--write]

needs the venv made by setup.sh (pyghidra runs on python 3.13, not 3.15). read-only by default: scripts run
in parallel and nothing is saved. with --write each request runs alone inside a transaction and the program is
saved after it, which matches what analyzeHeadless does without -readOnly.
"""
import argparse
import json
import os
import socketserver
import sys
import threading
import time
import traceback
from pathlib import Path


def parse_args():
    p = argparse.ArgumentParser()
    p.add_argument("project_dir")
    p.add_argument("project_name")
    p.add_argument("program", help="program path inside the project, e.g. default.xex")
    p.add_argument("--scripts", action="append", default=[], help="directory of ghidra scripts (repeatable)")
    p.add_argument("--socket", help="socket path (default <project dir>/<project name>.sock)")
    p.add_argument("--write", action="store_true", help="allow scripts to change and save the program")
    p.add_argument("--heap", default=os.environ.get("GHIDRA_HEADLESS_MAXMEM", "4G"), help="jvm max heap, e.g. 5G")
    return p.parse_args()


def main():
    args = parse_args()
    project_dir = str(Path(args.project_dir).expanduser().resolve())
    sock = args.socket or os.path.join(project_dir, args.project_name + ".sock")
    if len(sock.encode()) > 103:
        sys.exit(f"socket path too long for macos (104 bytes max): {sock}")
    if os.path.exists(sock):
        sys.exit(f"{sock} exists: a server may already be running (gs.py --ping), or delete it if stale")
    script_dirs = [Path(d).expanduser().resolve() for d in args.scripts]

    os.environ.setdefault("JAVA_HOME", "/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home")
    os.environ.setdefault("GHIDRA_INSTALL_DIR", os.popen("brew --prefix ghidra").read().strip() + "/libexec")
    import pyghidra
    t0 = time.time()
    from pyghidra.launcher import HeadlessPyGhidraLauncher
    launcher = HeadlessPyGhidraLauncher()
    launcher.add_vmargs(f"-Xmx{args.heap}")
    launcher.start()
    project = pyghidra.open_project(project_dir, args.project_name)
    program_path = args.program if args.program.startswith("/") else "/" + args.program
    program, consumer = pyghidra.consume_program(project, program_path)
    print(f"opened {program_path} in {time.time() - t0:.1f}s, listening on {sock}"
          f" ({'write' if args.write else 'read-only'})", flush=True)

    # java scripts load only from directories registered with ghidra's bundle host (what -scriptPath does)
    from generic.jar import ResourceFile
    from ghidra.app.script import GhidraScriptUtil, GhidraState, ScriptControls
    from java.io import File, PrintWriter, StringWriter
    from java.lang import System
    bundle_host = GhidraScriptUtil.acquireBundleHostReference()
    for d in script_dirs:
        bundle_host.add(ResourceFile(File(str(d))), True, False)

    load_lock = threading.Lock()
    write_lock = threading.Lock()
    stop = threading.Event()

    def find_script(name):
        p = Path(name).expanduser()
        if p.is_absolute():
            return p if p.exists() else None
        for d in script_dirs:
            if (d / name).exists():
                return d / name
        return None

    def strip_prefix(text, script_name):
        # println output carries a "<Script>.java> " prefix, drop it like the ghidra.sh wrappers do
        prefix = script_name + "> "
        return "".join(l[len(prefix):] if l.startswith(prefix) else l for l in text.splitlines(True))

    def run_script(req):
        path = find_script(req["script"])
        if path is None:
            return {"err": f"script not found: {req['script']} (looked in {', '.join(map(str, script_dirs))})\n",
                    "code": 2}
        def call():
            # same steps as pyghidra.ghidra_script, but loading (which compiles the script bundle) is not thread
            # safe, so only that part is serialized and the scripts themselves run in parallel
            with load_lock:
                source = ResourceFile(File(str(path)))
                provider = GhidraScriptUtil.getProvider(source)
                script = provider.getScriptInstance(source, PrintWriter(System.out))
            out_w, err_w = StringWriter(), StringWriter()
            controls = ScriptControls(PrintWriter(out_w, True), PrintWriter(err_w, True), pyghidra.task_monitor())
            script.setScriptArgs(req.get("args", []))
            script.execute(GhidraState(None, project, program, None, None, None), controls)
            return str(out_w), str(err_w)
        if args.write:
            with write_lock:
                with pyghidra.transaction(program, path.name):
                    out, err = call()
                program.save(path.name, pyghidra.task_monitor())
        else:
            out, err = call()
        return {"out": strip_prefix(out, path.name), "err": err, "code": 0}

    class Handler(socketserver.StreamRequestHandler):
        def handle(self):
            line = self.rfile.readline()
            if not line:
                return
            try:
                req = json.loads(line)
                cmd = req.get("cmd", "run")
                if cmd == "ping":
                    resp = {"out": f"{program_path} {'write' if args.write else 'read-only'} pid {os.getpid()}\n",
                            "code": 0}
                elif cmd == "stop":
                    resp = {"out": "stopping\n", "code": 0}
                    stop.set()
                else:
                    resp = run_script(req)
            except Exception:
                resp = {"err": traceback.format_exc(), "code": 1}
            self.wfile.write((json.dumps(resp) + "\n").encode())

    class Server(socketserver.ThreadingMixIn, socketserver.UnixStreamServer):
        daemon_threads = True

    server = Server(sock, Handler)
    os.chmod(sock, 0o600)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        stop.wait()
    except KeyboardInterrupt:
        pass
    finally:
        server.shutdown()
        server.server_close()
        os.unlink(sock)
        program.release(consumer)
        GhidraScriptUtil.releaseBundleHostReference()
        project.close()
        print("stopped", flush=True)


if __name__ == "__main__":
    main()
