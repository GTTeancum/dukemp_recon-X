#!/usr/bin/env python3
"""Independent legal vertex/color WC parity fixture; private generated copy only."""
import hashlib,pathlib,sys
if len(sys.argv)!=4:raise SystemExit("usage: prepare_xbox_gl1_wc_gpu_fixture.py COMPAT_CPP WC_HEADER NEW_CPP")
source,header,dst=map(pathlib.Path,sys.argv[1:])
raw=source.read_bytes()
before="631f314d53439bef54e1f6da4aed5c7f5a06c10a750f1e006704eef99d987d68"
after="b3c383982c6203441394527f56c74d13a8498ca59239a4035e5b9acf95c623a2"
actual=hashlib.sha256(raw).hexdigest()
assert actual in (before,after)
assert hashlib.sha256(header.read_bytes()).hexdigest()=="186cddee664d3a39e5c28a9203257598bbb920e69d02518e02f2ff4d997770e5"
s=raw.decode()
def edit(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b,1)
if actual==before:
 edit('#include "xbox_gl1_pixel_math.h"\n','#include "xbox_gl1_pixel_math.h"\n#if defined(DUKEMP_XBOX_GL1_WC_COPY) && DUKEMP_XBOX_GL1_WC_COPY\n#include "xbox_gl1_wc_copy.h"\n#endif\n')
 edit('        if (a.stride == a.bytes) memcpy(dst, src, (size_t)count * a.bytes);\n',
'''        if (a.stride == a.bytes) {
#if defined(DUKEMP_XBOX_GL1_WC_COPY) && DUKEMP_XBOX_GL1_WC_COPY
            if(!port_xbox_wc_copy_packed(dst,src,(size_t)count*a.bytes))
#endif
                memcpy(dst, src, (size_t)count * a.bytes);
        }
''')
assert hashlib.sha256(s.encode()).hexdigest()==after
s+='''
// For this detached synthetic fixture only: exact known current stage owner.
// Caller fences real GPU use and compares only the synthetic active spans.
extern "C" uint32_t duke_wc_gpu_stage_bytes(void) {
    return arena?stage_owned_bytes():0;
}
extern "C" uint32_t duke_wc_gpu_stage_aligned(void) {
    return arena&&!((uintptr_t)arena&15u);
}
extern "C" int duke_wc_gpu_stage_match(uint32_t off,const void *expected,uint32_t n) {
    return arena&&expected&&off<=arena_size&&n<=arena_size-off&&!memcmp(arena+off,expected,n);
}
'''
with dst.open("x") as f:f.write(s)
print("WC GPU fixture private compat",hashlib.sha256(s.encode()).hexdigest())
