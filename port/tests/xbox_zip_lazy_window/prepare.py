import json,struct,sys,zlib,zipfile,io
from pathlib import Path
root,out=map(Path,sys.argv[1:])
src=(root/'src/prism3d/vfs_zip.cpp').read_text(encoding='latin1')
for c in json.loads((root/'port/xbox_zip_lazy_window_overlay.json').read_text())['changes']:
    for n,a,b in c['edits']:
        if n=='src/prism3d/vfs_zip.cpp':
            assert src.count(a)==1,(n,a);src=src.replace(a,b,1)
a=src.index('static int zip_probe(const char *path);')
b=src.index('inline int read_archive(');c=src.index('static int zip_stat(',b)
text=src[:a]+'static void zip_reset(zip_stream_t *s,long pos);\nint zip_inflate(vfs_file *f,zip_stream_t *s);\n'+src[b:c]
raw=(root/'src/prism3d/vfs.cpp').read_text(encoding='latin1')
for x,y in [('vfs_file *vfs_new_file(vfs_inode *n)\n{','#define DIR_HASH_SIZE'),('void vfs_free_file(vfs_file *f)\n{','void vfs_free_mount('),('int vfs_put_inode(vfs_inode *n, int count)\n{','// The lists are sorted')]:
    i=raw.index(x);j=raw.index(y,i);text+=raw[i:j]
(out/'source_zip_stream.inc').write_text(text,encoding='latin1')
raw=bytearray();central=bytearray();cases=[];plain=[]
for k,size in enumerate((220000,240000,7000)):
    name=(b'fixed.bin',b'dynamic.bin',b'stored.bin')[k]
    data=bytes((((i%32768)*13+((i%32768)>>5)*7)&255) if k==0 else (((i%17)+65) if i%997<900 else ((i*37+i//11)&255)) if k==1 else ((i*23+7)&255) for i in range(size))
    if k<2:
        z=zlib.compressobj(6,zlib.DEFLATED,-15,8,zlib.Z_FIXED if k==0 else zlib.Z_DEFAULT_STRATEGY)
        packed=z.compress(data)+z.flush()
        assert packed[0]&7==(3 if k==0 else 5) and len(packed)<=32768 and zlib.decompress(packed,-15)==data
    else:packed=data
    crc=zlib.crc32(data);method=8 if k<2 else 0;offset=len(raw)
    raw+=struct.pack('<IHHHHHIIIHH',0x04034b50,20,0,method,0,0x21,crc,len(packed),size,len(name),0)+name
    pos=len(raw);raw+=packed
    central+=struct.pack('<IHHHHHHIIIHHHHHII',0x02014b50,20,20,0,method,0,0x21,crc,len(packed),size,len(name),0,0,0,0,0,offset)+name
    cases.append((method,size,len(packed),offset,pos));plain.append((name.decode(),data))
start=len(raw);raw+=central+struct.pack('<IHHHHIIH',0x06054b50,0,0,3,3,len(central),start,0)
with zipfile.ZipFile(io.BytesIO(raw)) as z:
    for n,data in plain:assert z.read(n)==data
(out/'fixture_cases.h').write_text('struct case_t{unsigned method,size,packed,offset,data;};\nstatic const case_t cases[]={'+','.join('{'+','.join(map(str,t))+'}' for t in cases)+'};\n')
dir=out/'bin/zip-lazy-data';dir.mkdir(parents=True,exist_ok=False);(dir/'fixture.zip').write_bytes(raw)
