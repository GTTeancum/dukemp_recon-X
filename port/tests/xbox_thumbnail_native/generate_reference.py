#!/usr/bin/env python3
"""Extract only the exact three original bitmap helper functions for detached tests."""
import hashlib
import sys
from pathlib import Path
if len(sys.argv)!=3:
    raise SystemExit("usage: generate_reference.py HBMP_CPP NEW_OUTPUT")
b=Path(sys.argv[1]).read_bytes()
if hashlib.sha256(b).hexdigest()!="590e878063995cb990857e4b55bd4ce0e2213bd99b7c7feeec47b07b4e4a73a9":
    raise SystemExit("unexpected original hbmp.cpp")
s=b.decode()
def func(head):
    if s.count(head)!=1:
        raise SystemExit("unexpected helper anchor: "+head)
    a=s.index(head);i=s.index("{",a);n=1;j=i+1
    while n:
        if j>=len(s):raise SystemExit("unterminated helper")
        if s[j]=="{":n+=1
        elif s[j]=="}":n-=1
        j+=1
    return s[a:j]
ref='''#include "p3/p3_image.h"
#include "p3/p3_render.h"
#include "p3/p3_system.h"
#include "p3/p3_containers.h"
#include "p3/p3_asm.h"

'''+ '\n\n'.join(func(h) for h in ("inline unsigned char *copy_rgb(", "void hbmp_flip(", "void hbmp_resample("))+'''
extern "C" void duke_thumbnail_reference(void *out, void *in)
{
    hbmp_t src, dst;
    src.x_size=640;src.y_size=480;src.type=RGB;src.surface=in;
    dst.x_size=128;dst.y_size=64;dst.type=RGB;dst.surface=out;
    hbmp_flip(RGB,640,480,in);
    hbmp_resample(&dst,&src);
}
extern "C" void duke_thumbnail_second_flip(void *line)
{
    hbmp_flip(RGB,640,1,line);
}
'''
if hashlib.sha256(ref.encode()).hexdigest()!="a92cee56bb16ae8e412a5b586c8951d0ed0377fe6daae8388d2c8ca0266e54e2":
    raise SystemExit("generated reference identity")
with Path(sys.argv[2]).open("xb") as out:
    out.write(ref.encode())
