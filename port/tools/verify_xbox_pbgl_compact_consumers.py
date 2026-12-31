#!/usr/bin/env python3
"""Prove every selected PBGL C recipient is compact-layout identical."""
import hashlib,json,pathlib,re,subprocess,sys
if len(sys.argv) not in (5,6): raise SystemExit('usage: verifier LLVM PBGL PORT OUT [PREFLIGHT_SHA]')
l,p,r,o=map(pathlib.Path,sys.argv[1:5]); src=o/'src'; ar=p/'libpbgl.lib'; h=p/'src/texture.h'; v=src/'mip-vfs.json'
selected={n+'.obj' for n in 'error fog immediate info light matrix memory misc state swizzle texenv texgen types'.split()}
explicit=[(o/'dual-color/generated/pbgl.c',o/'dual-color/owner-objects/xbox_pbgl_color_owner.obj',['-I'+str(p/'src')]),(src/'array_range.c',src/'xbox_pbgl_index_range.obj',['-I'+str(p/'src'),'-I'+str(r/'platform')])]
def need(test,why):
    if not test: raise SystemExit('compact mip ABI hold: '+str(why))
def read(*a): return subprocess.check_output([str(x) for x in a])
def sha(b): return hashlib.sha256(b).hexdigest()
def norm(b):
    need(len(b)>20 and b[:2]==b'\x4c\x01','i386 COFF');return b[:4]+bytes(4)+b[8:]
for path,want in ((src/'compact.c','397be71dae2ab45cf6c46c097ad723f0c8ea26865a4e4b4860366a2a3972cc13'),(src/'compact.h','8af3dcec3ddf5592be296a6eefe8aa18c6dd41be8bd2cfb1f44de868dbb64a55'),(h,'1e265cacec3c31c4214253e2954595023c929dae01c1c25894b9484a73442319'),(r/'platform/duke_mip_layout.h','1a3a9bdf458f7abcdedc067c7534bc862bf699a0ad8c37e2b4e2a052f60be4e1')):
    need(sha(path.read_bytes())==want,path)
need(json.loads(v.read_text())=={'version':0,'use-external-names':False,'roots':[{'type':'file','name':str(h),'external-contents':str(src/'compact.h')}]},'canonical mapped header')
arc_sha=sha(ar.read_bytes())
flags=['-I'+str(p/'include'),'-DXBOX','-DPBGL_VERSION=0.1','-DPBGL_GL_VERSION=1.2']
compact=['-ivfsoverlay',str(v),'-include',str(h)]
def compile(s,extra,overlay):return norm(read('nxdk-cc',*flags,*extra,*overlay,'-c','-o','-',s))
for s,obj,ex in explicit:
    need(compile(s,ex,[])==compile(s,ex,compact)==norm(obj.read_bytes()),obj)
entries=read(l/'llvm-ar','t',ar).decode().splitlines()
for name in sorted(selected | {'pbgl.obj','array.obj'}):
    a=[x for x in entries if pathlib.Path(x).name==name];need(len(a)==1,name)
    raw=read(l/'llvm-ar','p',ar,a[0]);need(raw==(p/'src'/name).read_bytes(),name+' archive/disk')
    s=p/'src'/name.replace('.obj','.c');ex=['-std=gnu11','-O2','-fno-addrsig']
    need(compile(s,ex,[])==compile(s,ex,compact)==norm(raw),name+' actual ABI')
owner=src/'xbox_pbgl_texture_slab.obj'
need(compile(src/'compact.c',['-I'+str(p/'src'),'-I'+str(r/'platform')],['-ivfsoverlay',str(v)])==norm(owner.read_bytes()),'actual compact owner replay')
need(sha(norm(owner.read_bytes()))=='8cf4ac325d3fa1830d087bb7b12f8b410a5d39dc54c7f4b1194fb0c08854885b','qualified compact owner pin')
stock=[x for x in entries if pathlib.Path(x).name=='texture.obj'];need(len(stock)==1,'stock texture archive member')
need(read(l/'llvm-ar','p',ar,stock[0])==(p/'src/texture.obj').read_bytes(),'stock texture archive/disk')
def defs(obj):return {(q[1],q[2]) for line in read(l/'llvm-nm','-g','--defined-only',obj).decode().splitlines() if len(q:=line.split())==3 and q[1] in ('T','B','D')}
base_defs=defs(p/'src/texture.obj');need(len(base_defs)==23 and base_defs==defs(src/'pbgl_texture_baseline.obj') and base_defs<=defs(owner) and len(defs(owner))==35,'exclusive complete stock texture API')
# Bind the actual archive and three explicit objects before/after link.
sig=sha(''.join([arc_sha,sha(owner.read_bytes()),*[sha(x[1].read_bytes()) for x in explicit]]).encode())
if len(sys.argv)==6:
    need(sig==sys.argv[5],'input changed during link')
    rows=[v.split() for v in (o/'main.map').read_text().splitlines()]
    actual={v[-1].split(':',1)[1] for v in rows if len(v)>=4 and v[-1].startswith('libpbgl:')}
    need(actual==selected,'actual selected archive owners '+str(sorted(actual)))
    for _,obj,_ in explicit:
        defs={q[2] for line in read(l/'llvm-nm','-g','--defined-only',obj).decode().splitlines() if len(q:=line.split())==3 and q[1] in ('T','D','B')}
        need(bool(defs),obj)
        for s in defs: need([v[-1] for v in rows if len(v)>=4 and v[1]==s]==[obj.name],s)
    # Public-only C++ frontend/display must not take private PBGL layout.
    for dep in src.glob('*.cpp.d'):
        d=re.sub(r'/+','/',dep.read_text());need(str(p/'src')+'/' not in d,dep)
    print('PASS compact mip ABI: exact selected 13 archive + 2 replacement C owners; no private C++ header')
else:
    print(sig)
