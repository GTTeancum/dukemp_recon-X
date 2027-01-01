#!/usr/bin/env python3
"""Actual source numeric observer helpers, synthetic positive counts only."""
import pathlib,json,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists()
edits=json.loads((root/'port/xbox_granny_retained_measure_overlay.json').read_text())['changes'][0]['edits']
blocks=[]
for a in ['#include "granny/controller.h"\n','#include "granny/animation_affector.h"\n']:
 e=[x for x in edits if x[1]==a];assert len(e)==1 and e[0][2].startswith(a);blocks.append(e[0][2][len(a):].encode())
v=(p/'prefix.cpp').read_bytes()+b''.join(blocks)+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='727dc0057f42f086480a41e6b36d76e1efab3e2bb72ab51e03d95dd7ab372d48',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
