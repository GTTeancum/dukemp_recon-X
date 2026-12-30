#include <windows.h>
#include <nxdk/mount.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>
#include "port.h"
#include "xbox_fd.h"
#include "xbox_files.h"
#include "xbox_memory.h"
#include "xbox_system.h"
struct receipt_t {
 uint32_t magic[4],version,size,sequence,status,checks,hold,total_pages,page_bytes,before,inside,after,
   a_bytes,b_bytes,readbacks,session_error,oversize_error,a_pending,a_flushed,b_pending,release_check;
};
static_assert(sizeof(receipt_t)==96,"receipt");
extern "C" {alignas(16) volatile receipt_t duke_lazy_store_receipt={{0x454b5544,0x5254534c,0x314b4d53,0x54504352},1,sizeof(receipt_t),0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};}
static const char home[]="E:\\DukeMP-lazy-store-smoke-v1",data[]="D:\\duke-store-smoke-data";
static const char ap[]="E:\\DukeMP-lazy-store-smoke-v1\\a.bin",bp[]="E:\\DukeMP-lazy-store-smoke-v1\\b.bin";
static unsigned char big[65537],readbuf[4096];
static bool ck(bool ok){if(ok)++duke_lazy_store_receipt.checks;return ok;}
static bool pages(uint32_t &out){port_xbox_memory_t v;if(!port_xbox_memory_info(&v)||v.page_bytes!=4096)return false;out=v.available_pages;return true;}
static bool match(int fd,const void *p,unsigned n){const unsigned char*b=(const unsigned char*)p;while(n){unsigned q=n<sizeof(readbuf)?n:sizeof(readbuf);if(port_xbox_fd_read(fd,readbuf,q)!=(int)q||memcmp(b,readbuf,q))return false;b+=q;n-=q;++duke_lazy_store_receipt.readbacks;}return true;}
static bool run(){
 auto&r=duke_lazy_store_receipt;port_xbox_memory_t v;
 if(!ck(port_xbox_system_start()))return false;
 if(!nxIsDriveMounted('E')&&!nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\"))return false;
 if(!ck(CreateDirectoryA(home,0)!=0&&port_xbox_set_paths(data,home)&&port_xbox_fd_init()))return false;
 if(!ck(port_xbox_memory_info(&v)&&v.page_bytes==4096))return false;r.total_pages=v.total_pages;r.page_bytes=v.page_bytes;
 int a=port_xbox_fd_open(ap,_O_RDWR|_O_CREAT|_O_EXCL|_O_BINARY,0666),b=port_xbox_fd_open(bp,_O_RDWR|_O_CREAT|_O_EXCL|_O_BINARY,0666);
 if(!ck(a>=0&&b>=0&&a!=b))return false;
 uint32_t before=0,inside=0,after=0;
 if(!ck(pages(before)))return false;port_store_begin();if(!ck(pages(inside)))return false;
 if(!ck(port_store_end()&&pages(after)))return false;
 r.before=before;r.inside=inside;r.after=after;r.release_check=(before>=inside+16&&after>=inside+16);
 if(!ck(r.release_check!=0))return false;
 for(unsigned i=0;i<sizeof(big);++i)big[i]=(unsigned char)(i*17u+1);
 if(!ck(port_store_write(a,"pre",3)==3))return false;
 port_store_begin();if(!ck(port_store_write(a,"abc",3)==3))return false;
 port_xbox_stat_t st;if(!ck(!port_xbox_fd_fstat(a,&st)))return false;r.a_pending=st.st_size;if(!ck(st.st_size==3))return false;
 if(!ck(port_store_write(b,"D",1)==1&&!port_xbox_fd_fstat(a,&st)))return false;r.a_flushed=st.st_size;if(!ck(st.st_size==6&&!port_xbox_fd_fstat(b,&st)))return false;r.b_pending=st.st_size;if(!ck(st.st_size==0))return false;
 if(!ck(port_store_write(a,big,65536)==65536&&port_store_write(a,big+65536,1)==1&&port_store_write(b,big,65537)==65537&&port_store_end()))return false;
 port_store_begin();if(!ck(port_store_write(a,"N",1)==1))return false;port_store_begin();if(!ck(port_store_write(a,"EST",3)==3&&port_store_end()))return false;
 if(!ck(port_store_write(a,"!",1)==1&&port_store_end()))return false;
 port_store_begin();if(!ck(port_store_write(-1,"bad",3)==3))return false;r.session_error=!port_store_end();if(!ck(r.session_error!=0))return false;
 port_store_begin();r.oversize_error=port_store_write(a,"x",UINT_MAX)==-1;if(!ck(r.oversize_error&&!port_store_end()))return false;
 if(!ck(!port_xbox_fd_fstat(a,&st)&&st.st_size==65548))return false;r.a_bytes=st.st_size;
 if(!ck(!port_xbox_fd_fstat(b,&st)&&st.st_size==65538))return false;r.b_bytes=st.st_size;
 if(!ck(port_xbox_fd_lseek(a,0,0)==0&&match(a,"preabc",6)&&match(a,big,sizeof(big))&&match(a,"NEST!",5)&&port_xbox_fd_read(a,readbuf,1)==0))return false;
 if(!ck(port_xbox_fd_lseek(b,0,0)==0&&match(b,"D",1)&&match(b,big,sizeof(big))&&port_xbox_fd_read(b,readbuf,1)==0))return false;
 return ck(!port_xbox_fd_close(a)&&!port_xbox_fd_close(b)&&port_xbox_fd_shutdown());
}
int main(){bool ok=run();duke_lazy_store_receipt.status=ok?1:2;duke_lazy_store_receipt.hold=ok?0:duke_lazy_store_receipt.checks+1;__atomic_store_n(&duke_lazy_store_receipt.sequence,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
