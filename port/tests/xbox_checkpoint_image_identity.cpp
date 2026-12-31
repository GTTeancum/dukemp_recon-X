// Detached numeric proof of the unchanged callback's second RGB resample.
// No game state, save metadata, files, audio, GPU or original images.
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "xbox_thumbnail_rgb.h"
#ifdef NXDK
#include <windows.h>
#endif
extern "C" void duke_thumbnail_reference(void*,void*);
extern "C" void duke_checkpoint_thumbnail_identity(void*,void*);
enum{W=640,H=480,TW=128,TH=64,FULL=W*H*3,THUMB=TW*TH*3,G=16,ROW=W*3};
struct Receipt{
 uint32_t magic[4],version,size,seq,status,checks,hold,cases,rows,raw_bytes,callback_bytes,source_bytes,guard_bytes;
};
static_assert(sizeof(Receipt)==64,"checkpoint image identity receipt");
extern "C" {alignas(16) volatile Receipt duke_checkpoint_image_identity={
 {0x454b5544,0x504d4843,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_checkpoint_image_identity;
alignas(16) static unsigned char full[FULL+2*G],saved[sizeof(full)],legacy_full[sizeof(full)],legacy[THUMB+2*G],
 rowthumb[THUMB+2*G],callback[THUMB+2*G],rowbuf[ROW+2*G];
static bool ck(bool ok){if(!ok){r.hold=r.checks+1;return false;}++r.checks;return true;}
static bool pull(void*ctx,unsigned y,unsigned char*out,size_t bytes){
 unsigned&rows=*static_cast<unsigned*>(ctx);
 if(y!=(rows*15u)/2u||y>=H||bytes!=ROW)return false;
 memcpy(out,full+G+y*ROW,ROW);++rows;return true;
}
static bool guard(const unsigned char*p,size_t n,unsigned char expected){
 for(unsigned i=0;i<G;++i)if(p[i]!=expected||p[G+n+i]!=expected)return false;
 r.guard_bytes+=2*G;return true;
}
static bool one(unsigned seed){
 memset(full,0xac,sizeof(full));
 for(unsigned i=0;i<FULL;++i)full[G+i]=(unsigned char)(31*i+17*(i/3u)+seed*(1u+i%23u));
 memcpy(saved,full,sizeof(full));memset(legacy_full,0xac,sizeof(legacy_full));
 // PBGL full read is bottom-up; actual original hbmp_flip restores top rows.
 for(unsigned y=0;y<H;++y)memcpy(legacy_full+G+y*ROW,full+G+(H-1-y)*ROW,ROW);
 memset(legacy,0x71,sizeof(legacy));memset(rowthumb,0x83,sizeof(rowthumb));
 memset(callback,0x45,sizeof(callback));memset(rowbuf,0x19,sizeof(rowbuf));
 duke_thumbnail_reference(legacy+G,legacy_full+G);unsigned rows=0;
 if(!ck(!memcmp(legacy_full,full,sizeof(full))))return false;r.source_bytes+=sizeof(full);
 if(!ck(port_xbox_thumbnail_rgb(W,H,TW,TH,rowbuf+G,ROW,rowthumb+G,THUMB,pull,&rows)&&rows==TH))return false;
 r.rows+=rows;
 if(!ck(!memcmp(legacy+G,rowthumb+G,THUMB)))return false;r.raw_bytes+=THUMB;
 // The actual callback still invokes the same original hbmp_resample with
 // 128x64 RGB source and destination. This is a second identity resample.
 duke_checkpoint_thumbnail_identity(callback+G,rowthumb+G);
 if(!ck(!memcmp(legacy+G,callback+G,THUMB)))return false;r.callback_bytes+=THUMB;
 if(!ck(!memcmp(full,saved,sizeof(full))))return false;r.source_bytes+=sizeof(full);
 if(!ck(guard(legacy,THUMB,0x71))||!ck(guard(rowthumb,THUMB,0x83))||
    !ck(guard(callback,THUMB,0x45))||!ck(guard(rowbuf,ROW,0x19)))return false;
 ++r.cases;return true;
}
int main(){
 bool ok=true;for(unsigned k=0;k<4&&ok;++k)ok=one(17u+k*11u);
 r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);
#ifdef NXDK
 for(;;)Sleep(1000);
#else
 printf("%s %u checks %u cases %u rows %u raw %u callback %u source %u guards\n",ok?"PASS":"HOLD",r.checks,r.cases,r.rows,r.raw_bytes,r.callback_bytes,r.source_bytes,r.guard_bytes);
 return ok?0:1;
#endif
}
