#!/usr/bin/env python3
"""
folds jadx's unrolled try/finally back into finally blocks, for the common shape

    try {                              try {
        BODY                               BODY
        CLEANUP;                 ->        RET
        RET                            } finally {
    } catch (Throwable th) {               CLEANUP;
        CLEANUP;                       }
        throw th;
    }

where CLEANUP is one statement repeated before each exit of the body (jadx copies the finally code to every exit).
the copies inside the body are removed only when they stand right before a return/throw/break/continue or at the
end of a branch; anything else is left alone and reported. run javac and bccompare.py afterwards.

usage: refinally.py <java file>...
"""
import re
import sys


def find_block_end(s, i):
    """index just past the } matching the { at s[i]."""
    depth = 0
    j = i
    in_str = None
    while j < len(s):
        c = s[j]
        if in_str:
            if c == "\\":
                j += 2
                continue
            if c == in_str:
                in_str = None
        elif c in "\"'":
            in_str = c
        elif c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return j + 1
        j += 1
    return -1


CATCH = re.compile(r'\} catch \(Throwable (\w+)\) \{\s*\n(\s*)([^\n;]+;)\s*\n\s*throw \1;\s*\n(\s*)\}')


def fold_once(s):
    for m in CATCH.finditer(s):
        cleanup = m.group(3).strip()
        # the try that this catch closes
        close = m.start()
        # walk back to the matching "try {"
        depth = 0
        j = close
        while j >= 0:
            if s[j] == "}":
                depth += 1
            elif s[j] == "{":
                depth -= 1
                if depth == 0:
                    break
            j -= 1
        if not s[:j].rstrip().endswith("try"):
            continue
        body = s[j + 1:close]
        # remove the copies of the cleanup at exits
        lines = body.split("\n")
        out = []
        removed = 0
        for k, line in enumerate(lines):
            if line.strip() == cleanup:
                nxt = next((x.strip() for x in lines[k + 1:] if x.strip()), "}")
                if nxt.startswith(("return", "throw", "break", "continue", "}")):
                    removed += 1
                    continue
            out.append(line)
        if removed == 0:
            continue
        ind = m.group(4)
        new_tail = "} finally {\n%s%s\n%s}" % (m.group(2), cleanup, ind)
        s = s[:j + 1] + "\n".join(out) + new_tail + s[m.end():]
        return s, True
    return s, False


def main():
    for f in sys.argv[1:]:
        s = open(f).read()
        n = 0
        while True:
            s, changed = fold_once(s)
            if not changed:
                break
            n += 1
        open(f, "w").write(s)
        print("%s: %d blocks folded" % (f, n))


if __name__ == "__main__":
    main()
