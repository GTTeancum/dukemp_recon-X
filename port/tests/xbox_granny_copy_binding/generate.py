#!/usr/bin/env python3
"""Positive typed model; original array owners and existing binding rebuild exact."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists()
def extract(name,start,end,digest):
 s=(root/name).read_bytes();assert s.count(start)==1;a=s.index(start);v=s[a:s.index(end,a)];assert hashlib.sha256(v).hexdigest()==digest;return v
v=(p/'prefix.cpp').read_bytes()+b'\n'+extract('src/granny/mesh_binding.cpp',b'void mesh_binding::Build(mesh &Mesh, skeleton *NewSkeleton)\n',b'\nuint32 mesh_binding::GetBoneOfPoint','90b89e385f23ca5105bc545b84a39e7fe8446773e8bf02be491c6f94f438bb84')+b'\n'+extract('src/granny/mesh.cpp',b'void mesh::FindHeaviestBones(mesh_binding const &Binding, array<uint32> &BoneOfPoint)\n',b'\nstatic void AddWeighted','2c749b69122c46a0ace4645cb7f20b319650d265777e9908a10e24e5368f529b')+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='ec7c4b1a446008208e298e88dc329a0a5c352b0884b18cf84c17fc27633c2a31',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
