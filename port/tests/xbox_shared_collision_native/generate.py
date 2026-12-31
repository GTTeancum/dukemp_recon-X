#!/usr/bin/env python3
"""Exact positive shared default collision-box test using supplied generated source."""
import argparse, hashlib, pathlib
p=pathlib.Path(__file__).resolve().parent
ap=argparse.ArgumentParser();ap.add_argument('baseline');ap.add_argument('candidate');ap.add_argument('vmath');ap.add_argument('cd_data');ap.add_argument('output');ap.add_argument('--native-wait',action='store_true');args=ap.parse_args()
sha=lambda s:hashlib.sha256(s.encode()).hexdigest()
raw,s,v,d=[pathlib.Path(getattr(args,k)).read_text() for k in ('baseline','candidate','vmath','cd_data')]
assert [sha(x) for x in (raw,s,v,d)]==['fe3199c6652192a74a4909e3964e5eb7b219478dc2498d1f03ad4c75a8385ba5','e574beeb4a0c794c455d16c01519e6b94864f05b5743bea57e63698fecbb716c','f0eb5fda68db06c74e4219d866b2ed5dd722940add4d95c341507f58a1c90663','bbef52487fb9d8527a04f652c5bb5f90443c577409f028dea77d4984bfa4fe82']
pre,template,post=[(p/k).read_text() for k in ('pre.cpp','template.inc','post.cpp')]
assert [sha(x) for x in (pre,template,post)]==['eb7cd6b639c57ec3b24d03394943858422a329bd5d9420dee47badc3e41fd496','e993fcd621315f99bb50d622ae67ab6d4df8571bf97765abd75e02bc605815a2','d382bcafec466ee2768de88d08890bb216a209ae54b313b298c526b74386cb55']
def extract(t,name):
 i=t.index(name);k=t.index('{',i);depth=1;j=k+1
 while depth:
  if t[j]=='{':depth+=1
  elif t[j]=='}':depth-=1
  j+=1
 return t[i:j]+'\n'
def owner(t,typ):
 return '\n'.join(extract(t,sig).replace('object_e::',typ+'::').replace('~object_e()', '~'+typ+'()') for sig in ('object_e::~object_e()','void object_e::build_collision_data()'))
funcs=''.join(extract(v,x) for x in ('void compute_limited_plane_intersection_c(','bool point_left(const vec3_t &p, const vec4_t &plane, const vec3_t &box)\n','int point_side(const vec3_t &p, const vec4_t &plane, const vec3_t &box)\n'))+d[d.index('bool cdata_clip_vector('):]
fixture=pre+'\n'+template+'\n'+owner(raw,'baseline_owner')+'\n'+owner(s,'shared_owner')+'\n'+funcs+'\n'+post
assert len(fixture.encode())==9449 and sha(fixture)=='b3d06fd38b431c957885cb91690eb9c93dabf18faf9f35a96ab3fd50fc7edccc'
if args.native_wait:
 end='    return 0;\n}\n';assert fixture.endswith(end);fixture='#include <windows.h>\n'+fixture[:-len(end)]+'    for (;;) Sleep(1000);\n}\n';assert sha(fixture)=='977e7c63da9493ef4a9e46f3873c504314262bbcbaa66f865aeb1319a0094db3'
with pathlib.Path(args.output).open('x') as f:f.write(fixture)
