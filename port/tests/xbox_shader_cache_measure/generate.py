#!/usr/bin/env python3
"""Synthetic typed allocation metadata only. Native observer body exact."""
import pathlib,sys,hashlib
p=pathlib.Path(__file__).resolve().parent;root=p.parents[2];out=pathlib.Path(sys.argv[1]);assert not out.exists()
s=(root/'port/include/xbox_shader_cache_measure.inc').read_bytes();assert hashlib.sha256(s).hexdigest()=='b0db02d8ad56341b9a0cfb1703a02d85b0095388aaff0817643ca771df1d8023'
for a in [b'#include "xbox_memory.h"\n',b'_Static_assert(sizeof(cshader_t)==28&&sizeof(cspass_t)==200&&sizeof(sinst_t)==44&&\n    sizeof(c_item_t)==152&&offsetof(c_item_t,name)==88&&memory_manager::SECLEVEL_AR_SIZE==256,"compiled shader ABI");\n']:
 assert s.count(a)==1;s=s.replace(a,b'')
v=(p/'prefix.cpp').read_bytes()+s+(p/'suffix.cpp').read_bytes();assert hashlib.sha256(v).hexdigest()=='dd8e9ecd9a4781d8547eed23a891d7a476ac027225e598189be274ba37bddd28',(len(v),hashlib.sha256(v).hexdigest());out.write_bytes(v)
