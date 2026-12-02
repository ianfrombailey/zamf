#!/usr/bin/env python3
"""
writes compile-only stubs for sdks the game's java calls but doesn't carry (ad networks, amazon drm ...): every
class, constructor, method and field that classes-orig.jar references in the given packages, with the kind of call
(static, interface, virtual) taken from the bytecode, plus the sdk types game classes extend or implement.
output goes to tools/javastubs/<package path>/<Class>.java; existing files are overwritten.

usage: refstubs.py <package prefix>...     e.g. refstubs.py com.google.ads com.inmobi
"""
import re
import subprocess
import sys
import zipfile
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ORIG = "/Users/ian/Documents/Code/zamf-ghidra/classes-orig.jar"
JAVAP = "/opt/homebrew/opt/openjdk@21/libexec/openjdk.jdk/Contents/Home/bin/javap"
OUT = ROOT / "tools" / "javastubs"

# supertypes the bytecode doesn't show (sdk classes' own parents), needed so game code can use them as views
SUPERS = {
    "com.google.ads.AdView": "android.widget.RelativeLayout",
    "com.inmobi.androidsdk.IMAdView": "android.widget.RelativeLayout",
    "com.jumptap.adtag.JtAdView": "android.widget.RelativeLayout",
    "com.millennialmedia.android.MMAdView": "android.widget.RelativeLayout",
    "com.mobclix.android.sdk.MobclixAdView": "android.widget.RelativeLayout",
    "com.mobclix.android.sdk.MobclixIABRectangleMAdView": "com.mobclix.android.sdk.MobclixAdView",
    "com.mobclix.android.sdk.MobclixMMABannerXLAdView": "com.mobclix.android.sdk.MobclixAdView",
    "com.jumptap.adtag.utils.JtException": "java.lang.Exception",
    "com.unity3d.player.UnityPlayerActivity": "android.app.Activity",
    "com.google.android.maps.MapActivity": "android.app.Activity",
    "com.amazon.android.framework.prompt.Prompt": "java.lang.Object",
    "com.amazon.android.framework.exception.KiwiException": "java.lang.Exception",
    "com.amazon.android.framework.prompt.SimplePrompt": "com.amazon.android.framework.prompt.Prompt",
    "com.google.android.maps.MapView": "android.widget.FrameLayout",
    "com.unity3d.player.UnityPlayerNativeActivity": "android.app.NativeActivity",
    "com.unity3d.player.UnityPlayerProxyActivity": "android.app.Activity",
}
# interfaces sdk classes implement, and sdk types that are interfaces though the bytecode never calls through them
IMPLEMENTS = {"com.google.ads.AdView": "com.google.ads.Ad", "com.google.ads.InterstitialAd": "com.google.ads.Ad"}
INTERFACES = {"com.google.ads.Ad"}
# checked exceptions sdk constructors declare (game code catches them)
CTOR_THROWS = {"com.jumptap.adtag.JtAdView": "com.jumptap.adtag.utils.JtException",
               "com.jumptap.adtag.JtAdInterstitial": "com.jumptap.adtag.utils.JtException"}
# android parents without a no-argument constructor
NEEDS_CONTEXT = {"android.widget.RelativeLayout", "android.widget.FrameLayout"}

PRIM = {"V": "void", "Z": "boolean", "B": "byte", "C": "char", "S": "short", "I": "int", "J": "long", "F": "float",
        "D": "double"}


def jtype(desc, i=0):
    """(java type, next index) for the descriptor at i."""
    dims = 0
    while desc[i] == "[":
        dims += 1
        i += 1
    if desc[i] == "L":
        j = desc.index(";", i)
        t = desc[i + 1:j].replace("/", ".").replace("$", ".")
        i = j + 1
    else:
        t = PRIM[desc[i]]
        i += 1
    return t + "[]" * dims, i


def params(desc):
    res = []
    i = 1
    while desc[i] != ")":
        t, i = jtype(desc, i)
        res.append(t)
    ret, _ = jtype(desc, i + 1)
    return res, ret


def default(t):
    if t == "void":
        return ""
    if t == "boolean":
        return " return false;"
    if t in PRIM.values():
        return " return 0;"
    return " return null;"


def main():
    prefixes = [p.replace(".", "/") + "/" for p in sys.argv[1:]]
    names = [n[:-6].replace("/", ".") for n in zipfile.ZipFile(ORIG).namelist() if n.endswith(".class")]
    classes = defaultdict(lambda: {"kind": "class", "methods": {}, "fields": {}, "ctors": set(), "decl": None})
    implementers = defaultdict(list)  # sdk interface -> list of {java signature of public methods}
    cur_ifaces = []
    cur_methods = None
    dotted_re = re.compile(r'\b(' + "|".join(re.escape(p.replace("/", ".")) for p in prefixes) + r')[\w.$]+')
    for i in range(0, len(names), 300):
        out = subprocess.run([JAVAP, "-c", "-p", "-cp", ORIG] + names[i:i + 300], capture_output=True,
                             text=True).stdout
        for line in out.splitlines():
            # supertypes of game classes
            m = re.match(r'^[\w ]*(?:class|interface) [\w.$]+(?: extends ([\w.$,<> ?]+?))?(?: implements ([\w.$, <>?]+))? ?\{?$',
                         line)
            if m:
                cur_ifaces = [re.sub(r'<.*', '', t.strip()) for t in (m.group(2) or "").split(",") if t.strip()]
                cur_ifaces = [t for t in cur_ifaces if any(t.replace(".", "/").startswith(p) for p in prefixes)]
                cur_methods = set()
                for t in cur_ifaces:
                    implementers[t.replace("$", ".")].append(cur_methods)
                for grp, kind in ((m.group(1), None), (m.group(2), "interface")):
                    for t in (grp or "").split(","):
                        t = re.sub(r'<.*', '', t.strip())
                        if t and any(t.replace(".", "/").startswith(p) for p in prefixes):
                            c = classes[t.replace("$", ".")]
                            if kind:
                                c["kind"] = "interface"
                continue
            # member declarations: sdk types in signatures, and public methods of sdk interface implementers
            if line.startswith("  ") and not line.startswith("   ") and line.rstrip().endswith(";") and "(" in line:
                for t in dotted_re.findall(line) and [x.group(0) for x in dotted_re.finditer(line)]:
                    classes[t.replace("$", ".")]
                if cur_methods is not None and line.strip().startswith("public") and " static " not in line:
                    sig = re.sub(r'\b(final|synchronized|native) ', '', line.strip().rstrip(";"))
                    sig = re.sub(r'\s+throws .*$', '', sig).replace("$", ".")
                    mm = re.match(r'public (.+) (\w+)\((.*)\)$', sig)
                    if mm:
                        cur_methods.add((mm.group(1), mm.group(2), mm.group(3)))
                continue
            for x in dotted_re.finditer(line.split("//", 1)[-1].replace("/", ".")):
                classes[x.group(0).replace("$", ".").rstrip(".")]
            m = re.search(r'(invoke\w+|getstatic|putstatic|getfield|putfield|new|checkcast|instanceof|ldc)\s+#\d+(?:,\s*\d+)?\s+'
                          r'// (?:Method|InterfaceMethod|Field|class) ([\w/$]+)(?:\.("?[\w<>$]+"?):(\S+))?', line)
            if not m:
                continue
            op, owner, name, desc = m.groups()
            if not any(owner.startswith(p) for p in prefixes):
                continue
            cname = owner.replace("/", ".").replace("$", ".")
            c = classes[cname]
            if op == "invokeinterface":
                c["kind"] = "interface"
            if name is None:
                continue
            name = name.strip('"')
            if op.startswith("invoke"):
                if name == "<init>":
                    c["ctors"].add(desc)
                else:
                    c["methods"][(name, desc)] = op == "invokestatic"
            else:
                c["fields"][name] = (desc, op in ("getstatic", "putstatic"))
    for n in list(CTOR_THROWS.values()):
        if any(n.replace(".", "/").startswith(p) for p in prefixes):
            classes[n]
    for n in INTERFACES:
        classes[n]["kind"] = "interface"
    for n in SUPERS:
        if any(n.replace(".", "/").startswith(p) for p in prefixes):
            classes[n]
    for iface, sets in implementers.items():
        common = set.intersection(*sets) if sets else set()
        c = classes[iface]
        c["kind"] = "interface"
        c["impl"] = sorted(common)
    for cname, c in sorted(classes.items()):
        parts = cname.split(".")
        # nested classes: a capitalised part followed by more parts
        top = len(parts)
        for k in range(len(parts) - 1):
            if parts[k][:1].isupper():
                top = k + 1
                break
        outer = parts[:top]
        if top != len(parts):
            continue
        path = OUT / "/".join(outer[:-1]) / (outer[-1] + ".java")
        path.parent.mkdir(parents=True, exist_ok=True)
        lines = ["package %s;" % ".".join(outer[:-1]), "",
                 "// compile-only stub generated by tools/refstubs.py from what classes-orig.jar references."]
        lines += body(cname, c, classes, "")
        path.write_text("\n".join(lines) + "\n")
        print(path.relative_to(ROOT))


def body(cname, c, classes, ind):
    simple = cname.split(".")[-1]
    iface = c["kind"] == "interface"
    static = "static " if ind else ""
    sup = SUPERS.get(cname)
    ext = " extends " + sup if sup and not iface else ""
    if cname in IMPLEMENTS:
        ext += " implements " + IMPLEMENTS[cname]
    out = [ind + "public %s%s %s%s {" % (static, "interface" if iface else "class", simple, ext)]
    sbody = " super(null); " if sup in NEEDS_CONTEXT else ""
    if sup and not iface and not c["ctors"]:
        out.append(ind + "    protected %s() {%s}" % (simple, sbody))
    for name, (desc, st) in sorted(c["fields"].items()):
        t, _ = jtype(desc)
        out.append(ind + "    public %s%s %s;" % ("static " if st else "", t, name))
    for desc in sorted(c["ctors"]):
        ps, _ = params(desc)
        thr = " throws " + CTOR_THROWS[cname] if cname in CTOR_THROWS else ""
        out.append(ind + "    public %s(%s)%s {%s}" % (simple, ", ".join("%s p%d" % (t, i) for i, t in enumerate(ps)),
                                                          thr, sbody))
    if c["ctors"] and "()V" not in c["ctors"] and not iface:
        out.append(ind + "    protected %s() {%s}" % (simple, sbody))
    for (name, desc), st in sorted(c["methods"].items()):
        # lifecycle methods come from the android parent (game classes override them as protected)
        if sup and sup.startswith("android.") and re.fullmatch(r"on[A-Z]\w*", name):
            continue
        ps, ret = params(desc)
        args = ", ".join("%s p%d" % (t, i) for i, t in enumerate(ps))
        if iface and not st:
            out.append(ind + "    %s %s(%s);" % (ret, name, args))
        else:
            out.append(ind + "    public %s%s %s(%s) {%s }" % ("static " if st else "", ret, name, args, default(ret)))
    have = {name for name, _ in c["methods"]}
    for ret, name, ps in c.get("impl", []):
        if name in have:
            continue
        args = ", ".join("%s p%d" % (t.strip(), i) for i, t in enumerate(x for x in ps.split(",") if x.strip()))
        out.append(ind + "    %s %s(%s);" % (ret, name, args))
    for n, nc in sorted(classes.items()):
        if n.startswith(cname + ".") and n.count(".") == cname.count(".") + 1:
            out += body(n, nc, classes, ind + "    ")
    out.append(ind + "}")
    return out


if __name__ == "__main__":
    main()
