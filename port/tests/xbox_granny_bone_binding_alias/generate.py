#!/usr/bin/env python3
"""Pure original name-lookup subdomain; synthetic rest-tag transform."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists()
def extract(name,start,end,digest_prefix):
 s=(root/name).read_bytes();assert s.count(start)==1;a=s.index(start);v=s[a:s.index(end,a)] if end else s[a:];assert hashlib.sha256(v).hexdigest().startswith(digest_prefix);return v
text1=extract('src/granny/text.cpp',b'int CompareText(char const *A, char const *B, bool &AHasMore, bool &BHasMore, bool CaseCounts)\n',b'\nbool TextStartsEqual','bbbc6cb7')
text2=extract('src/granny/text.cpp',b'int CompareText(char const *A, char const *B, bool CaseCounts)\n',b'\nbool TextIsEqual','f3307baf')
find=extract('src/granny/matrix_multiply.cpp',b'bone *FindBone(skeleton &Skeleton, string const &Name)\n',None,'60fc56bd');assert find.count(b'\n{\n')==1;find=find.replace(b'\n{\n',b'\n{\n ++find_calls;\n')
build=extract('src/granny/bone_binding.cpp',b'int bone_binding::Build(skeleton &From, skeleton &To, skeleton &Object, uint32 Count, string const *Names)\n',b'\nbone_binding::bone_binding()','af6d54b7')
a=b'\t\tbone *ToBone = FindBone(To, Names[Index]);\n\t\tbone *ObjectBone = FindBone(Object, Names[Index]);';b=b'\t\tbone *ToBone = (&To == &From) ? FromBone : FindBone(To, Names[Index]);\n\t\tbone *ObjectBone = (&Object == &From) ? FromBone : ((&Object == &To) ? ToBone : FindBone(Object, Names[Index]));';assert build.count(a)==1
v=(p/'prefix.cpp').read_bytes()+b'\n'+text1+b'\n'+text2+b'\n'+find+b'\n'+build.replace(b'::Build(',b'::BuildBase(')+b'\n'+build.replace(a,b).replace(b'::Build(',b'::BuildFast(')+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='67cab4a274a9fa3e405c6d0d9f8035bff1c5829dd5905aa2cd91b13d3ee67a16',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
