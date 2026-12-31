// Detached proof of stable reserve/commit source-shaped owner, synthetic bytes.
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
#include "xbox_lightmap.h"
extern "C" int port_xbox_lightmap_fixture_release();
struct Owner {uint32_t magic[4],version,size,seq,status,requests,growths,requested,committed,reserved,free_before,free_after;};
extern "C" volatile Owner duke_xbox_lightmap_receipt;
struct Receipt {uint32_t magic[4],version,size,seq,status,checks,hold,before,small,mid,full,after,stable,zero_pages,kept_bytes;};
static_assert(sizeof(Receipt)==72,"fixture ABI");
extern "C" {alignas(16) volatile Receipt duke_lightmap_fixture={{0x454b5544,0x514d414c,0x314c4758,0x54504352},1,sizeof(Receipt)};}
static volatile Receipt&r=duke_lightmap_fixture;
static bool ck(bool b){++r.checks;if(!b){r.hold=r.checks;return false;}return true;}
static uint32_t free_pages(){MM_STATISTICS s={};s.Length=sizeof(s);return NT_SUCCESS(MmQueryStatistics(&s))?s.AvailablePages:UINT32_MAX;}
static unsigned char val(unsigned i){return (unsigned char)(i*13u+(i>>8)+71u);}
static bool preserve(unsigned char*p,unsigned size){for(unsigned i=0;i<size;++i)if(p[i]!=val(i))return ck(false);r.kept_bytes+=size;return ck(true);}
static bool fresh(unsigned char*p,unsigned start,unsigned end){for(unsigned i=start;i<end;i+=4096){if(!ck(p[i]==0&&p[i+4095]==0))return false;++r.zero_pages;}return true;}
static bool protect(unsigned char*p,unsigned at,DWORD state){
 MEMORY_BASIC_INFORMATION m={};if(!ck(VirtualQuery(p+at,&m,sizeof(m))==sizeof(m)))return false;return ck(m.State==state);
}
static bool run(){
 r.before=free_pages();unsigned char*p=port_xbox_lightmap_surface(16,16,16,16,1);r.small=free_pages();
 if(!ck(p&&duke_xbox_lightmap_receipt.committed==4096&&duke_xbox_lightmap_receipt.reserved==266240&&duke_xbox_lightmap_receipt.growths==1)||!fresh(p,0,4096)||!protect(p,0,MEM_COMMIT)||!protect(p,4096,MEM_RESERVE))return false;
 for(unsigned i=0;i<4096;++i)p[i]=val(i);
 unsigned char*q=port_xbox_lightmap_surface(32,32,64,64,1);r.mid=free_pages();
 if(!ck(q==p&&duke_xbox_lightmap_receipt.committed==20480&&duke_xbox_lightmap_receipt.growths==2)||!preserve(p,4096)||!fresh(p,4096,20480)||!protect(p,16384,MEM_COMMIT)||!protect(p,20480,MEM_RESERVE))return false;
 for(unsigned i=4096;i<20480;++i)p[i]=val(i);
 if(!ck(port_xbox_lightmap_surface(8,8,8,8,1)==p&&duke_xbox_lightmap_receipt.committed==20480&&duke_xbox_lightmap_receipt.growths==2)||!preserve(p,20480))return false;
 if(!ck(!port_xbox_lightmap_surface(65535,65535,8,8,1)&&duke_xbox_lightmap_receipt.committed==20480)||!preserve(p,20480))return false;
 q=port_xbox_lightmap_surface(16,16,16,16,2);r.full=free_pages();
 if(!ck(q==p&&duke_xbox_lightmap_receipt.committed==266240&&duke_xbox_lightmap_receipt.growths==3)||!preserve(p,20480)||!fresh(p,20480,266240)||!protect(p,262144,MEM_COMMIT))return false;
 r.stable=1;if(!ck(port_xbox_lightmap_fixture_release()))return false;r.after=free_pages();return ck(r.after>=r.full&&r.zero_pages==65);
}
int main(){r.status=3;bool ok=run();r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
