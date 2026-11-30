#!/bin/sh
# makes the python 3.13 venv the ghidra server runs in, from the jpype and pyghidra wheels that ship with ghidra.
# pyghidra needs jpype, which has no build for python 3.15. needs: brew install python@3.13
set -e
here="$(cd "$(dirname "$0")/.." && pwd)"
wheels="$(brew --prefix ghidra)/libexec/Ghidra/Features/PyGhidra/pypkg/dist"
/opt/homebrew/bin/python3.13 -m venv "$here/.venv"
"$here/.venv/bin/pip" install -q --no-index -f "$wheels" pyghidra
echo "venv ready: $here/.venv"
