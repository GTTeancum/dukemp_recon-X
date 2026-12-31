#!/usr/bin/env python3
"""Detached exact original BMP writer source; synthetic memory sinks only."""
import pathlib,hashlib,subprocess,sys,json
if len(sys.argv)!=5:
    raise SystemExit("usage: BMP_CPP OVERLAY_JSON OWNED_HEADER LLVM_BIN")
src,overlay,header_file,llvm=map(pathlib.Path,sys.argv[1:])
def read(p,expected):
    b=p.read_bytes()
    if hashlib.sha256(b).hexdigest()!=expected:
        raise SystemExit("unexpected input "+str(p))
    return b.decode()
original=read(src,"79acc50b5268d83d0a59c6e7f07e141448bc4bcef08b1f76cd6075206595f885")
o=json.loads(read(overlay,"27817fd30ba82684f689f514a37c51ac6bce2d313f996ce38f9119850fb2d7ef"))
header=read(header_file,"e226b9f61411d440d765f68201e689d2a03524a2f5c45d5eb9ce15e34c4d01e2")
candidate=original
for path,a,b in o["changes"][0]["edits"]:
    if path=="src/duke_base/bitmap_file.cpp":
        assert candidate.count(a)==1
        candidate=candidate.replace(a,b,1)
assert hashlib.sha256(candidate.encode()).hexdigest()=="63685d5aaffb23af87e91d84f1fc648c0a2d5ebd377bc2de86db2cd0e20bd931"
baseline=original[original.index("bool write_bmp("):]
candidate=candidate[candidate.index('#if defined(DUKEMP_XBOX) && defined(DUKEMP_XBOX_BMP128_OWNED)\nstatic bool write_bmp_impl'):]
prefix=r'''
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#pragma pack(push,2)
struct BITMAPFILEHEADER {uint16_t bfType;uint32_t bfSize;uint16_t bfReserved1,bfReserved2;uint32_t bfOffBits;};
#pragma pack(pop)
struct BITMAPINFOHEADER {uint32_t biSize;int32_t biWidth,biHeight;uint16_t biPlanes,biBitCount;uint32_t biCompression,biSizeImage;int32_t biXPelsPerMeter,biYPelsPerMeter;uint32_t biClrUsed,biClrImportant;};
struct BITMAPINFO {BITMAPINFOHEADER bmiHeader;unsigned char color[4];};
static_assert(sizeof(BITMAPFILEHEADER)==14&&sizeof(BITMAPINFOHEADER)==40,"Win32 header ABI");
enum {RGB=1};
struct hbmp_t {unsigned short x_size,y_size;int type;void *surface;};
static unsigned allocs,frees;static bool reject_alloc;
static void *mem_sys_alloc(unsigned n){++allocs;if(reject_alloc)return nullptr;void*p=malloc(n);if(p)memset(p,0x61,n);return p;}
static void mem_sys_free(void*p){++frees;free(p);}
enum{MAX=24576};
struct Sink {unsigned calls,n[3],mode[3];long returned[3];unsigned char data[3][MAX];};
static long vfs_write(void*file,const void*buf,unsigned bytes){
 auto&s=*(Sink*)file;unsigned k=s.calls++;
 if(k>=3||bytes>MAX)abort();s.n[k]=bytes;memcpy(s.data[k],buf,bytes);
 long result=s.mode[k]==0?bytes:s.mode[k]==1?bytes-1:s.mode[k]==2?0:-1;
 s.returned[k]=result;return result;
}
'''
suffix=r'''
static unsigned cases,guard;static uint64_t exact_bytes;
static void ck(bool yes){if(!yes)abort();}
alignas(16) static unsigned char pixels[MAX+32],saved[MAX+32];
static Sink old_sink,new_sink;
static void compare(unsigned w,unsigned h,unsigned mode,bool use_owned,bool fail_alloc){
 bool selected=use_owned&&w==128&&h==64;
 unsigned pitch=(w*3+3)&~3u,n=pitch*h;ck(n<=MAX);
 memset(pixels,0xe3,sizeof(pixels));
 for(unsigned i=0;i<n;++i)pixels[16+i]=(unsigned char)(i*13u+(i>>3)*73u+mode);
 memcpy(saved,pixels,sizeof(pixels));
 hbmp_t bmp={(unsigned short)w,(unsigned short)h,RGB,pixels+16};
 memset(&old_sink,0,sizeof(old_sink));memset(&new_sink,0,sizeof(new_sink));
 for(unsigned i=0;i<3;++i)old_sink.mode[i]=new_sink.mode[i]=(mode>>(2*i))&3u;
 allocs=frees=0;reject_alloc=fail_alloc;
 bool a=baseline_write_bmp(&old_sink,&bmp);
 ck(allocs==1&&frees==(fail_alloc?0u:1u)&&!memcmp(pixels,saved,sizeof(pixels)));
 unsigned expected_calls=fail_alloc?2u:3u;
 ck(old_sink.calls==expected_calls&&a==!fail_alloc);
 allocs=frees=0;
 bool b=use_owned?write_bmp_owned_rgb128(&new_sink,&bmp):write_bmp(&new_sink,&bmp);
 // Exact selected path intentionally removes redundant allocation; don't force that allocation failure in selected case.
 ck(a==b&&new_sink.calls==expected_calls&&allocs==(selected?0u:1u)&&frees==(selected||fail_alloc?0u:1u));
 for(unsigned i=0;i<expected_calls;++i){
  ck(old_sink.n[i]==new_sink.n[i]&&old_sink.returned[i]==new_sink.returned[i]);
  ck(!memcmp(old_sink.data[i],new_sink.data[i],old_sink.n[i]));exact_bytes+=old_sink.n[i];
 }
 ck(!memcmp(pixels,saved,sizeof(pixels)));exact_bytes+=sizeof(pixels);++cases;
 for(unsigned i=0;i<16;++i){ck(pixels[i]==0xe3&&pixels[16+n+i]==0xe3);guard+=2;}
 // Original exact fixed header, independently constructed little-endian size and dimensions.
 if(selected){
  unsigned char filehead[14]={0x42,0x4d,0x36,0x60,0,0,0,0,0,0,0x36,0,0,0};
  unsigned char info[40]={0x28,0,0,0,0x80,0,0,0,0x40,0,0,0,1,0,24,0};
  ck(old_sink.n[0]==14&&old_sink.n[1]==40&&old_sink.n[2]==MAX);
  ck(!memcmp(old_sink.data[0],filehead,14)&&!memcmp(old_sink.data[1],info,40));exact_bytes+=54;
 }
}
int main(){
 for(unsigned mode=0;mode<64;++mode){
  compare(128,64,mode,true,false);compare(128,64,mode,false,false);
  compare(4,5,mode,false,false);compare(7,3,mode,false,false);
  compare(4,5,mode,false,true);compare(4,5,mode,true,false);
 }
 printf("PASS %u exact writer calls/cases %llu bytes %u guards\n",cases,(unsigned long long)exact_bytes,guard);
}
'''
host=prefix+'\n#define write_bmp baseline_write_bmp\n'+baseline+'\n#undef write_bmp\n'+header+'\n#define DUKEMP_XBOX 1\n#define DUKEMP_XBOX_BMP128_OWNED 1\n'+candidate+'\n'+suffix
assert hashlib.sha256(host.encode()).hexdigest()=="b15d6635d3bab57e6daa4e5324ff536262344113aab1eceeb4ab4196e3f549a8"
for o in (0,2):
    ir=subprocess.check_output([str(llvm/"clang++"),"-std=c++17","-O"+str(o),"-Wall","-Wextra","-Werror","-fsanitize=undefined","-fsanitize-undefined-trap-on-error","-x","c++","-emit-llvm","-S","-o","-","-"],input=host.encode())
    q=subprocess.check_output([str(llvm/"lli")],input=ir,text=False)
    assert q.decode().strip()=="PASS 384 exact writer calls/cases 12631680 bytes 12288 guards"
    print("O"+str(o)+": "+q.decode().strip())
