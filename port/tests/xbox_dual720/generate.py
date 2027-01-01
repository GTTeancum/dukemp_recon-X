from pathlib import Path
import hashlib,sys
if len(sys.argv)!=4 or sys.argv[1] not in ('--pbkit','--display'):
    raise SystemExit('usage: generate.py --pbkit|--display INPUT OUTPUT')
mode=sys.argv[1]
source,out=map(Path,sys.argv[2:]);base=source.read_bytes()
G=b'#if defined(DUKEMP_XBOX_DUAL_COLOR_720P) && DUKEMP_XBOX_DUAL_COLOR_720P\n'
def one(data,a,b):
 assert data.count(a)==1,(a,data.count(a));return data.replace(a,b,1)
if mode=='--display':
    t0=base
    expected={
        'd94e730f5695b2a5c10155b405d9dca4a6fb1068c2cc3cc5525aa34d4d875bff':'90108660ddd56d114f1ffa8f404cc0a057637808de08f4d8fb693324be08f86b',
        'e614991a2707a07deeebf5b86f2b6b65449480d73c77fefb71842d83820a1eac':'aac9fc2f593dfc0b68bf4cb0e72f2fe9d3115f9d692df5a2329e42bbb2cea866',
        'ab2c507b68d7df0bb70a008cb3de0e08abed4699cc176439bc6a71ab1f4b32d1':'8220d84e141a51b227ebeb20d8d8f64e73fec021d56ddd4d19ef3d9d7faf1c17',
    }[hashlib.sha256(t0).hexdigest()]
    a=b'    if (!duke_pbkit_color_request(width==640&&height==480?2u:3u)) {\n'
    t=one(t0,a,G+b'    if (!duke_pbkit_color_request((width==640&&height==480)||(width==1280&&height==720)?2u:3u)) {\n#else\n'+b'#line '+str(t0[:t0.index(a)].count(b'\n')+1).encode()+b'\n'+a+b'#endif\n#line '+str(t0[:t0.index(a)].count(b'\n')+2).encode()+b'\n')
    assert hashlib.sha256(t).hexdigest()==expected
    out.write_bytes(t)
    print(hashlib.sha256(t).hexdigest(),len(t))
    raise SystemExit(0)
s0=base;s=s0
assert hashlib.sha256(s0).hexdigest()=='0b3dadd51aeb5776b821220fe0cee389ec5ae2a89bc7c2c3c86150a0bc68ec9b'
a=b' if(m.width!=640||m.height!=480||m.bpp!=32||!f||(f&4095)||phys!=pb_OldVideoStart||MmQueryAllocationSize((PVOID)f)!=1228800u||pb_FrameBuffersCount!=2||pb_FBGlobalSize!=2457600u||phys>0x04000000u-1228800u||base>0x04000000u-pb_FBGlobalSize||!(phys+1228800u<=base||base+pb_FBGlobalSize<=phys))return 0;\n'
s=one(s,a,G+b''' if(m.width==1280&&m.height==720){
  const DWORD surface=3686400u, color_bytes=2u*surface;
  const DWORD depth=pb_DepthStencilAddr&0x03ffffffu;
  // The exact three existing allocation owners, checked before ordinary retirement.
  if(m.bpp!=32||m.refresh!=60||!f||(f&4095)||phys!=pb_OldVideoStart||
     !pb_FrameBuffersAddr||!pb_DepthStencilAddr||(base&0x3fff)||(depth&0x3fff)||
     pb_FrameBuffersCount!=2||pb_FrameBuffersWidth!=1280||pb_FrameBuffersHeight!=720||
     pb_FrameBuffersPitch!=5120||pb_DepthStencilPitch!=5120||
     pb_FBSize!=surface||pb_DSSize!=surface||pb_FBGlobalSize!=color_bytes||
     pb_FBAddr[0]!=pb_FrameBuffersAddr||pb_FBAddr[1]!=pb_FrameBuffersAddr+surface||pb_FBAddr[2]||
     pb_DSAddr!=pb_DepthStencilAddr||
     phys>0x04000000u-surface||base>0x04000000u-color_bytes||depth>0x04000000u-surface||
     !(phys+surface<=base||base+color_bytes<=phys)||
     !(phys+surface<=depth||depth+surface<=phys)||
     !(depth+surface<=base||base+color_bytes<=depth)||
     MmQueryAllocationSize((PVOID)f)!=surface||
     MmQueryAllocationSize((PVOID)pb_FrameBuffersAddr)!=color_bytes||
     MmQueryAllocationSize((PVOID)pb_DepthStencilAddr)!=surface)return 0;
 } else
#endif
'''+b'#line '+str(s0[:s0.index(a)].count(b'\n')+1).encode()+b'\n'+a)
a=b'    if(d_request){VIDEO_MODE dmode=XVideoGetMode();if(dmode.width!=640||dmode.height!=480||dmode.bpp!=32||pb_ColorFmt!=NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8)return -31;}\n'
s=one(s,a,G+b'''    if(d_request){
        VIDEO_MODE dmode=XVideoGetMode();
        if(dmode.width==1280&&dmode.height==720){
            uintptr_t f=(uintptr_t)XVideoGetFB();
            if(dmode.bpp!=32||dmode.refresh!=60||pb_ColorFmt!=NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8||
               !f||(f&4095)||MmQueryAllocationSize((PVOID)f)!=3686400u)return -31;
        } else if(dmode.width!=640||dmode.height!=480||dmode.bpp!=32||pb_ColorFmt!=NV097_SET_SURFACE_FORMAT_COLOR_LE_A8R8G8B8)return -31;
    }
#else
'''+b'#line '+str(s0[:s0.index(a)].count(b'\n')+1).encode()+b'\n'+a+b'#endif\n#line '+str(s0[:s0.index(a)].count(b'\n')+2).encode()+b'\n')
assert hashlib.sha256(s).hexdigest()=='d92e3026ca1937df58236e3d40a6d633f8f9044e10a27ac932aeb1bbfd1ce4d6'
out.write_bytes(s)
print(hashlib.sha256(s).hexdigest(),len(s))
