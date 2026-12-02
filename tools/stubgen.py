#!/usr/bin/env python3
"""
writes a compile-only stub source for a class in a jar (all public and protected members, method bodies that throw),
from javap. used for android classes that lost methods the game's code still calls: the stub goes on the
bootclasspath ahead of android.jar, with the extra methods added by hand.

usage: stubgen.py <jar> <class> > Stub.java      (nested classes of <class> are included)
"""
import re
import subprocess
import sys
import zipfile

JAVAP = "/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home/bin/javap"


def javap(jar, cls):
    return subprocess.run([JAVAP, "-constants", "-cp", jar, cls], capture_output=True, text=True).stdout


def default_return(ret):
    return "" if ret == "void" else " throw new RuntimeException(\"stub\");"


def body(jar, cls, indent, nested):
    out = []
    text = javap(jar, cls)
    lines = text.splitlines()
    hi = [i for i, l in enumerate(lines) if re.match(r'^(public|protected|abstract|final|static|\s)*.*(class|interface|enum) ', l)
          and not l.startswith("Compiled")][0]
    head = lines[hi]
    simple = cls.split("$")[-1].split(".")[-1]
    head = head.replace(cls.replace("$", "."), simple).rstrip(" {")
    head = re.sub(r'\bclass [\w.]+\.' + simple + r'\b', 'class ' + simple, head)
    head = re.sub(r'([\w.]+)\$(\w+)', r'\1.\2', head)
    if nested:
        head = re.sub(r'^(public |protected )?', r'\1static ', head) if " enum " not in head and "interface" not in head \
            else head
    is_enum = "extends java.lang.Enum<" in head
    is_iface = " interface " in " " + head
    if is_enum:
        head = re.sub(r'\s*extends java\.lang\.Enum<.*$', '', head)
        head = re.sub(r'\b(final |abstract )', '', head).replace(" class ", " enum ")
    out.append(indent + head + " {")
    consts = []
    members = []
    for l in lines[hi + 1:]:
        l = l.strip()
        if not l or l == "}" or l.startswith("Compiled"):
            continue
        l = re.sub(r'([\w.]+)\$(\w+)', r'\1.\2', l)
        if is_enum and re.match(r'public static final [\w.]+ \w+;$', l) and l.split()[3] == cls.replace("$", ".") \
                .split(".")[-1] or (is_enum and re.match(r'public static final ' + re.escape(cls.replace("$", ".")) +
                                                             r' \w+;$', l)):
            consts.append(l.split()[-1].rstrip(";"))
            continue
        if is_enum and (" values()" in l or " valueOf(java.lang.String)" in l):
            continue
        if "(" in l:
            m = re.match(r'(.*?)([\w.<>\[\], ?]+) (\w+)\((.*)\)(.*);$', l)
            if m is None:
                # constructor
                m2 = re.match(r'(.*?)([\w.]+)\((.*)\)(.*);$', l)
                mods, params, rest = m2.group(1), m2.group(3), m2.group(4)
                args = ", ".join("%s p%d" % (t.strip(), i) for i, t in enumerate(split_params(params)))
                if is_enum:
                    continue
                members.append(indent + "    %s%s(%s)%s {%s}" % (mods, simple, args, rest, ""))
                continue
            mods, ret, name, params, rest = m.groups()
            args = ", ".join("%s p%d" % (t.strip(), i) for i, t in enumerate(split_params(params)))
            if " abstract " in " " + l or is_iface:
                members.append(indent + "    %s%s %s(%s)%s;" % (mods, ret, name, args, rest))
            else:
                members.append(indent + "    %s%s %s(%s)%s {%s }" % (mods, ret, name, args, rest,
                                                                    default_return(ret)))
        else:
            m = re.match(r'(.*) = (.*);$', l)
            if m:
                members.append(indent + "    " + l)
            elif "static final" in l:
                members.append(indent + "    " + l.rstrip(";") + " = " + init_for(l) + ";")
            else:
                members.append(indent + "    " + l)
    if is_enum:
        out.append(indent + "    " + ", ".join(consts) + ";")
    out += members
    for n in nested_of(jar, cls):
        out += body(jar, n, indent + "    ", True)
    out.append(indent + "}")
    return out


def init_for(l):
    t = l.split()[-2]
    return {"int": "0", "long": "0", "boolean": "false", "float": "0", "double": "0", "byte": "0", "short": "0",
            "char": "0"}.get(t, "null")


def split_params(p):
    p = p.strip()
    if not p:
        return []
    res, depth, cur = [], 0, ""
    for c in p:
        if c == "<":
            depth += 1
        elif c == ">":
            depth -= 1
        if c == "," and depth == 0:
            res.append(cur)
            cur = ""
        else:
            cur += c
    res.append(cur)
    return res


def nested_of(jar, cls):
    prefix = cls.replace(".", "/") + "$"
    names = [n[:-6] for n in zipfile.ZipFile(jar).namelist() if n.startswith(prefix) and n.endswith(".class")]
    return [n.replace("/", ".") for n in sorted(names) if "$" not in n[len(prefix):]]


def main():
    jar, cls = sys.argv[1], sys.argv[2]
    pkg = cls.rsplit(".", 1)[0]
    print("package %s;\n" % pkg)
    print("// compile-only stub of %s, generated by tools/stubgen.py from %s." % (cls, jar.split("/")[-1]))
    print("\n".join(body(jar, cls, "", False)))


if __name__ == "__main__":
    main()
