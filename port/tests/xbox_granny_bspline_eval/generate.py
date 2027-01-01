#!/usr/bin/env python3
"""Independent O0/O2 original scalar formula parity, positive synthetic data."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert out.is_dir()
s=(root/'src/granny/bspline_motion.cpp').read_bytes();assert hashlib.sha256(s).hexdigest()=='ef9f38644643f47aa9ebc0fae5540ce24d320a51db3b46a68a20d7d2e20e3e2c';a=b'// The weights of the four values of a cubic piece.';z=b'inline void Negate(real32 *Rotation)';assert s.count(a)==s.count(z)==1;body=s[s.index(a):s.index(z)];assert hashlib.sha256(body).hexdigest()=='a9d20553346f2b82fb2abe523414d62e7e2a8e7f2f5f215059d62716e6476033'
for name,h in [('base','1e058c92be2b01688848a14e234f8379af7841858aca06d4d675a6a4a71fd660'),('fast','5378341d130a46ad145264a4419a979e116efc16fa6f6623d59e2b4ddffbaf30')]:
 ns=b'cas_'+name.encode();v=b'#include "granny/granny_types.h"\n\nnamespace '+ns+b' {\n\n'+body+b'}\n';v+=b'\nextern "C" void evaluate_'+name.encode()+b'(unsigned c,unsigned d,float time,const float*k,const float*v,float*out){\n if(c==3)'+ns+b'::EvaluatePosition(d,time,k,v,out);\n else if(c==4)'+ns+b'::EvaluateRotation(d,time,k,v,out);\n else '+ns+b'::EvaluateScale(d,time,k,v,out);\n}\n';assert hashlib.sha256(v).hexdigest()==h;(out/(name+'.cpp')).write_bytes(v)
assert hashlib.sha256((p/'harness.cpp').read_bytes()).hexdigest()=='733cc6e1fe598dc24c5212ca1ed852823bba1ede2ed58ea4c7ec92cabec089b5'
