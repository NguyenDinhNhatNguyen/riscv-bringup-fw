#!/usr/bin/env python3
"""Run apps and read their results (the lib/test.h protocol).

  run.py parse LOG [LOG...]                 table of results from saved logs
  run.py cmd --log out.log -- CMD ARGS...   run a command (simulator, VP) and read its output
  run.py serial --port COM5 [--load-cmd "..."] --log out.log
                                            run the load command, then read the board UART
Exit code: 0 all PASS, 1 any FAIL or no result, 2 timeout or tool error.
"""
import argparse
import re
import shlex
import subprocess
import sys
import time
from pathlib import Path

BEGIN_RE = re.compile(r"^TEST (\S+) BEGIN")
RESULT_RE = re.compile(r"^TEST (\S+) RESULT (PASS|FAIL) (\d+)/(\d+)")
CHECK_RE = re.compile(r"^CHECK (\d+) (PASS|FAIL|SKIP) (.*)")
TRAP_RE = re.compile(r"^TRAP mcause=(\S+) mepc=(\S+)")


def parse(text):
    """Return a list of results, one per TEST seen: dict(name, status, passed, total, skipped, failed_checks)."""
    tests, cur = [], None
    for raw in text.splitlines():
        line = raw.strip("\r")
        m = BEGIN_RE.match(line)
        if m:
            cur = {"name": m.group(1), "status": "NO RESULT", "passed": 0, "total": 0,
                   "skipped": 0, "failed_checks": []}
            tests.append(cur)
            continue
        if cur is None:
            continue
        m = CHECK_RE.match(line)
        if m:
            if m.group(2) == "SKIP":
                cur["skipped"] += 1
            elif m.group(2) == "FAIL":
                cur["failed_checks"].append(f"{m.group(1)}: {m.group(3)}")
            continue
        m = TRAP_RE.match(line)
        if m:
            cur["status"] = "TRAP"
            cur["failed_checks"].append(f"trap mcause={m.group(1)} mepc={m.group(2)}")
            continue
        m = RESULT_RE.match(line)
        if m and m.group(1) == cur["name"]:
            cur.update(status=m.group(2), passed=int(m.group(3)), total=int(m.group(4)))
    return tests


def table(rows):
    """rows: (source, result dict). Markdown table."""
    out = ["| source | test | status | passed | skipped | failed checks |", "|---|---|---|---|---|---|"]
    for src, r in rows:
        out.append(f"| {src} | {r['name']} | {r['status']} | {r['passed']}/{r['total']} | {r['skipped']} | "
                   f"{'; '.join(r['failed_checks'])} |")
    return "\n".join(out)


def verdict(results):
    if not results:
        return 1
    return 0 if all(r["status"] == "PASS" for r in results) else 1


def finished(text):
    return any(RESULT_RE.match(l.strip("\r")) or TRAP_RE.match(l.strip("\r")) for l in text.splitlines())


def report(src, text, log):
    if log:
        Path(log).parent.mkdir(parents=True, exist_ok=True)
        Path(log).write_text(text, encoding="utf-8")
    results = parse(text)
    print(table([(src, r) for r in results]) if results else f"{src}: no TEST lines found")
    return verdict(results)


def cmd_parse(args):
    rows = []
    for p in args.logs:
        res = parse(Path(p).read_text(encoding="utf-8", errors="replace"))
        rows += [(Path(p).name, r) for r in res] or [(Path(p).name, {"name": "-", "status": "NO RESULT",
                                                                    "passed": 0, "total": 0, "skipped": 0,
                                                                    "failed_checks": []})]
    print(table(rows))
    return verdict([r for _, r in rows])


def cmd_cmd(args):
    cmd = args.command[1:] if args.command[:1] == ["--"] else args.command
    if not cmd:
        print("ERROR: give the command after --", file=sys.stderr)
        return 2
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, errors="replace", timeout=args.timeout)
    except subprocess.TimeoutExpired as e:
        report(" ".join(cmd), (e.stdout or "") if isinstance(e.stdout, str) else "", args.log)
        print(f"TIMEOUT after {args.timeout} s", file=sys.stderr)
        return 2
    except OSError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 2
    return report(Path(cmd[0]).name, p.stdout + p.stderr, args.log)


def cmd_serial(args):
    try:
        import serial  # pyserial
    except ImportError:
        print("ERROR: pip install pyserial", file=sys.stderr)
        return 2
    if not args.port:
        print("ERROR: set --port (PORT in target.mk or on the make command line)", file=sys.stderr)
        return 2
    with serial.Serial(args.port, args.baud, timeout=0.2) as ser:
        ser.reset_input_buffer()
        if args.load_cmd:
            # The user's own load command from target.mk, split like a shell would, run without a shell.
            rc = subprocess.call(shlex.split(args.load_cmd))
            if rc:
                print(f"ERROR: load command exited {rc}", file=sys.stderr)
                return 2
        text, end = "", time.monotonic() + args.timeout
        while time.monotonic() < end and not finished(text):
            text += ser.read(4096).decode("utf-8", errors="replace")
    rc = report(args.port, text, args.log)
    if not finished(text):
        print(f"TIMEOUT after {args.timeout} s", file=sys.stderr)
        return 2
    return rc


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="mode", required=True)
    p = sub.add_parser("parse")
    p.add_argument("logs", nargs="+")
    c = sub.add_parser("cmd")
    c.add_argument("--log")
    c.add_argument("--timeout", type=float, default=600)
    c.add_argument("command", nargs=argparse.REMAINDER)
    s = sub.add_parser("serial")
    s.add_argument("--port")
    s.add_argument("--baud", type=int, default=115200)
    s.add_argument("--timeout", type=float, default=30)
    s.add_argument("--load-cmd", default="")
    s.add_argument("--log")
    args = ap.parse_args(argv)
    return {"parse": cmd_parse, "cmd": cmd_cmd, "serial": cmd_serial}[args.mode](args)


if __name__ == "__main__":
    sys.exit(main())
