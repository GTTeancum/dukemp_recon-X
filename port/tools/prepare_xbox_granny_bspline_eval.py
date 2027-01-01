#!/usr/bin/env python3
"""Generate exact unchanged original pure B-spline evaluation in build dir."""
import hashlib,pathlib,sys
if len(sys.argv)!=3:raise SystemExit('usage: prepare_xbox_granny_bspline_eval.py ORIGINAL_CPP OUTPUT_CPP')
s=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.sha256(s).hexdigest()!='ef9f38644643f47aa9ebc0fae5540ce24d320a51db3b46a68a20d7d2e20e3e2c':raise SystemExit('unexpected original owner')
a=b'// The weights of the four values of a cubic piece.';z=b'inline void Negate(real32 *Rotation)';assert s.count(a)==s.count(z)==1;body=s[s.index(a):s.index(z)]
assert hashlib.sha256(body).hexdigest()=='a9d20553346f2b82fb2abe523414d62e7e2a8e7f2f5f215059d62716e6476033' and body.count(b'inline void GetWeights(')==1
out=b'#include "granny/granny_types.h"\n\nnamespace cas {\n\n'+body.replace(b'inline void GetWeights(',b'__attribute__((used)) inline void GetWeights(')+b'}\n';assert hashlib.sha256(out).hexdigest()=='45a7aada2e3dc3ffc29db749f95ab116995c7e20427bc8e40f5be7c4e9a4e927'
p=pathlib.Path(sys.argv[2]);
if not p.exists() or p.read_bytes()!=out:p.write_bytes(out)
