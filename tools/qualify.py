#!/usr/bin/env python3
"""
qualifies class names that an obfuscated field of the same name hides (jadx2 output of proguard code): at each
javac "non-static variable X cannot be referenced from a static context" or "<type> cannot be dereferenced" error
the class name at the caret gets the package prefix. run on a build log, rebuild, repeat until none are left.

usage: qualify.py <javac log> [<package>]   (default: from the import of that name, else the file's package)
"""
import re,sys,collections
log=open(sys.argv[1]).read().splitlines(); pkg_arg=sys.argv[2] if len(sys.argv)>2 else None
fix=collections.defaultdict(set)
for i,l in enumerate(log):
    m=re.match(r'^(\S+\.java):(\d+): error: (non-static variable \w+ cannot be referenced from a static context|\w+ cannot be dereferenced)',l)
    if m:
        src=log[i+1]; caret=log[i+2].index('^')
        fix[m.group(1)].add((int(m.group(2)),caret,src))
        continue
    # a field hides an imported or same-package class: Name.member( reported as a missing or unsuitable member
    m=re.match(r'^(\S+\.java):(\d+): error: (cannot find symbol|no suitable method found|method \w+ in .* cannot be applied)',l)
    if m and i+2<len(log) and '^' in log[i+2]:
        src=log[i+1]; caret=log[i+2].index('^')
        k=caret
        while k>0 and src[k-1]!='.' and (src[k-1].isalnum() or src[k-1]=='_'): k-=1
        if k>0 and src[k-1]=='.':
            j=k-1
            while j>0 and (src[j-1].isalnum() or src[j-1]=='_'): j-=1
            name=src[j:k-1]
            f=m.group(1)
            text=open(f).read()
            import os
            same=os.path.exists(os.path.join(os.path.dirname(f),name+'.java'))
            if name and (re.search(r'^import [\w.]+\.'+name+';',text,re.M) or same) and src[j-1:j]!='.':
                fix[f].add((int(m.group(2)),j,src))
for f,items in fix.items():
    text=open(f).read()
    lines=text.split('\n')
    own=re.search(r'^package ([\w.]+);',text,re.M).group(1)
    for ln,col,src in sorted(items,key=lambda x:(x[0],-x[1])):
        line=lines[ln-1]
        # identifier at or before the caret: for "cannot be dereferenced" the caret is on the dot
        j=col
        if line[j]=='.':
            k=j
            while k>0 and (line[k-1].isalnum() or line[k-1]=='_'): k-=1
            j=k
        k=j
        while k<len(line) and (line[k].isalnum() or line[k]=='_'): k+=1
        name=line[j:k]
        if not name or line[j-1:j]=='.' : continue
        # a nested type of this file with that name is what the code means: leave it
        if re.search(r'\n[ \t]+(?:[\w ]+ )?(?:class|interface|enum) '+re.escape(name)+r'\b',text): continue
        m=re.search(r'^import ([\w.]+)\.'+name+';',text,re.M)
        pkg=pkg_arg or (m.group(1) if m else own)
        lines[ln-1]=line[:j]+pkg+'.'+line[j:]
    open(f,'w').write('\n'.join(lines))
    print(f,len(items))
