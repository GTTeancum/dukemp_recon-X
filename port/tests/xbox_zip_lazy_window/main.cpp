// Actual source ZIP stream lifetime and ordinary synthetic file A/B.
#include <windows.h>
#include <nxdk/mount.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "xbox_fd.h"
#include "xbox_files.h"
#include "fixture_cases.h"
extern "C" size_t dlmalloc_footprint(void),dlmalloc_usable_size(void*);
extern "C" int dlmalloc_trim(size_t);
enum {N=12,MAX=240000};
struct sample_t{uint32_t footprint,pages,usable,owners;};
struct receipt_t{
 uint32_t magic[4],version,size,seq,status,checks,hold,lazy;
 uint32_t stream_size,window_size,preflight_calls,preflight_bytes,read_calls,read_bytes,
    opened,whole_reads,partial_reads,closed,window_owners,allocs,frees,failed_allocs,negative_pass,trim;
 sample_t before,all_open,after_whole,after_partial,closed_sample,trimmed;
};
static_assert(sizeof(receipt_t)==204,"ZIP lazy fixture ABI");
extern "C" {alignas(16) volatile receipt_t duke_zip_lazy_fixture={
 {0x454b5544,0x5750495a,0x314c5a4c,0x54504352},1,sizeof(receipt_t)
};}
static volatile receipt_t&r=duke_zip_lazy_fixture;
static void finish(){r.status=r.hold?2:1;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
static void req(bool ok){++r.checks;if(!ok){r.hold=r.checks;finish();}}
struct allocation_t{void*p;unsigned size,usable;};
static allocation_t owners[128];static uint32_t live_usable,live_count,fail_size;
extern "C" void*mem_sys_alloc(unsigned n){
 if(fail_size==n){fail_size=0;++r.failed_allocs;return 0;}
 void*p=malloc(n);req(p!=0);unsigned j=0;while(j<128&&owners[j].p)++j;req(j<128);
 size_t z=dlmalloc_usable_size(p);req(z>=n&&z<=UINT32_MAX-live_usable);owners[j]={p,n,(unsigned)z};++live_count;live_usable+=(unsigned)z;++r.allocs;return p;
}
extern "C" void mem_sys_free(void*p){if(!p)return;unsigned j=0;while(j<128&&owners[j].p!=p)++j;req(j<128&&live_count&&live_usable>=owners[j].usable);live_usable-=owners[j].usable;--live_count;owners[j]={};free(p);++r.frees;}
extern "C" void error(const char*,...){req(false);}
static void*own_copy(void*d,const void*s,unsigned n){return memcpy(d,s,n);}
extern "C" {
void*(__cdecl *mm_memcpy)(void*,const void*,unsigned)=own_copy;
void*(__cdecl *fixture_inflate_alloc)(unsigned)=mem_sys_alloc;
void(__cdecl *fixture_inflate_free)(void*)=mem_sys_free;
void*(__cdecl *fixture_inflate_copy)(void*,const void*,unsigned)=own_copy;
}
#define P3_API
#define __declspec(x)
#define _iobuf _PDCLIB_file_t
#define _read port_xbox_fd_read
#define _lseek port_xbox_fd_lseek
#define _close port_xbox_fd_close
#include "source_zip_stream.inc"
static_assert(sizeof(z_inflate_state_t)==0x90&&ZIP_IN_SIZE==32768&&ZIP_WINDOW_SIZE==98176&&ZIP_DICT_SIZE==32768,"actual original capacities");
#if defined(DUKEMP_XBOX_ZIP_LAZY_WINDOW)
static_assert(sizeof(zip_stream_t)==32928,"lazy owner extent");
#else
static_assert(sizeof(zip_stream_t)==131100,"original owner extent");
#endif
static unsigned char output[MAX+1],packed[32768];
static zip_archive_t archive_owner;
static vfs_mount mount_owner;
static zip_entry_t entries[3];static vfs_inode nodes[3];static vfs_file*files[N];
static vfs_ops actual_ops={};
static void sample(volatile sample_t&s){MM_STATISTICS m={};m.Length=sizeof(m);req(NT_SUCCESS(MmQueryStatistics(&m)));s.footprint=(uint32_t)dlmalloc_footprint();s.pages=m.AvailablePages;s.usable=live_usable;s.owners=live_count;}
static unsigned char fixture_byte(unsigned k,unsigned i){
 return (unsigned char)(k==0?((i%32768)*13+((i%32768)>>5)*7)&255:k==1?(i%997<900?i%17+65:(i*37+i/11)&255):(i*23+7)&255);
}
static bool matches(const unsigned char*p,unsigned k,unsigned at,unsigned n){
 if(at>cases[k].size||n>cases[k].size-at)return false;
 for(unsigned i=0;i<n;i++)if(p[i]!=fixture_byte(k,at+i))return false;
 return true;
}
// Before actual ZIP loop, independently prove exact decoder state/resumption
// on these trusted synthetic payloads, with a bound on source-call count.
static void preflight(unsigned k,bool whole){
 const auto&c=cases[k];req(c.packed<=sizeof(packed)&&read_archive(&archive_owner,c.data,packed,c.packed)==(int)c.packed);
 req((packed[0]&7)==(k==0?3:5));z_inflate_state_t z={};z_inflate_block_init(&z);
 unsigned cap=whole?c.size:ZIP_WINDOW_SIZE,origin=0,total=0;
 z.window=z.next_out=output;z.avail_out=cap;z.next_in=packed;z.avail_in=c.packed;
 for(unsigned call=0;call<16;++call){
  unsigned char*old=z.next_out;int rc=z_inflate_block(&z);++r.preflight_calls;
  req(z.next_out>=old&&z.next_out<=output+cap);
  unsigned n=(unsigned)(z.next_out-old),at=origin+(unsigned)(old-output);req(at==total&&matches(old,k,at,n));total+=n;r.preflight_bytes+=n;
  if((rc==0||rc==-EAGAIN)&&z.last&&total==c.size){z_inflate_destroy(&z);return;}
  if(rc==0&&!z.last)continue;
  req(!whole&&rc==-ENOSPC&&z.next_out==output+cap&&total<c.size);
  unsigned shift=cap-ZIP_DICT_SIZE;memmove(output,output+shift,ZIP_DICT_SIZE);origin+=shift;z.next_out-=shift;
  z.avail_out=cap-ZIP_DICT_SIZE;if(z.avail_out>c.size-total)z.avail_out=c.size-total;
 }
 req(false);
}
static bool ready(vfs_file*f){return f->stream&&f->stream->z.window==f->stream->buffer&&f->stream->window_size==ZIP_WINDOW_SIZE;}
static bool no_window(vfs_file*f){
#if defined(DUKEMP_XBOX_ZIP_LAZY_WINDOW)
 auto*s=f->stream;return s&&!s->buffer&&!s->z.window&&!s->z.next_out&&!s->window_size&&!s->z.avail_out&&!s->z.hufts&&!s->z.avail_in;
#else
 return ready(f);
#endif
}
static void reset_check(vfs_file*f){auto*s=f->stream;req(s&&s->window_pos==0&&s->file_pos==((zip_entry_t*)f->inode->priv)->data&&s->z.avail_in==0&&s->z.hufts==0&&s->z.next_out==s->z.window);}
static void read_exact(vfs_file*f,unsigned k,unsigned n,bool whole=false){
 unsigned at=(unsigned)f->pos,left=cases[k].size-at,expect=n<left?n:left;
 memset(output,0x5a,expect+1);long rc=zip_read(f,output,n,&f->pos);
 req(rc==(long)expect&&f->pos==(long)(at+expect)&&output[expect]==0x5a&&matches(output,k,at,expect));
 ++r.read_calls;r.read_bytes+=expect;if(whole)++r.whole_reads;else if(expect)++r.partial_reads;
}
static void seek(vfs_file*f,long at,int how,long expected){req(zip_seek(f,at,how)==expected&&f->pos==expected);}
int main(){
#if defined(DUKEMP_XBOX_ZIP_LAZY_WINDOW)
 r.lazy=1;
#endif
 r.stream_size=sizeof(zip_stream_t);r.window_size=ZIP_WINDOW_SIZE;
 req(nxIsDriveMounted('E')||nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\"));
 const char*home="E:\\DukeMP-lazy-zip-fixture";req(CreateDirectoryA(home,NULL)!=0);
 req(port_xbox_set_paths("D:\\zip-lazy-data",home)&&port_xbox_fd_init());
 int fd=port_xbox_fd_open("D:\\zip-lazy-data\\fixture.zip",_O_RDONLY|_O_BINARY,0);req(fd>=3);
 archive_owner.fd=fd;archive_owner.pos=0;InitializeCriticalSection(&archive_owner.lock);
 mount_owner.priv=&archive_owner;
 for(unsigned k=0;k<3;k++){const auto&c=cases[k];entries[k].method=(unsigned short)c.method;entries[k].packed_size=c.packed;entries[k].size=c.size;entries[k].offset=c.offset;
  nodes[k].refs=1;nodes[k].mount=&mount_owner;nodes[k].mode=_S_IFREG;nodes[k].ops=&actual_ops;nodes[k].priv=&entries[k];}
 z_inflate_global_init();
 for(unsigned k=0;k<2;k++){preflight(k,true);preflight(k,false);}
 req(r.preflight_bytes==920000&&!live_count&&!live_usable);(void)dlmalloc_trim(0);sample(r.before);
 for(unsigned i=0;i<N;i++){unsigned k=i&1;vfs_file*f=zip_open(&nodes[k],_O_RDONLY,0);req(f&&!VFS_IS_ERR(f)&&f->inode==&nodes[k]&&f->pos==0&&no_window(f));reset_check(f);files[i]=f;++r.opened;}
 req(nodes[0].refs==7&&nodes[1].refs==7&&mount_owner.refs==12&&entries[0].data==(long)cases[0].data&&entries[1].data==(long)cases[1].data);sample(r.all_open);
 for(unsigned i=0;i<4;i++){read_exact(files[i],i&1,cases[i&1].size,true);req(no_window(files[i]));reset_check(files[i]);}
 seek(files[0],0,SEEK_SET,0);read_exact(files[0],0,cases[0].size,true);req(no_window(files[0]));reset_check(files[0]);
 read_exact(files[6],0,0);req(no_window(files[6]));sample(r.after_whole);
#if defined(DUKEMP_XBOX_ZIP_LAZY_WINDOW)
 fail_size=sizeof(zip_stream_t);vfs_file*bad=zip_open(&nodes[0],_O_RDONLY,0);
 req((long)bad==-ENOMEM&&!fail_size&&nodes[0].refs==7&&mount_owner.refs==12);++r.negative_pass;
 fail_size=ZIP_WINDOW_SIZE;long rc=zip_read(files[4],output,123,&files[4]->pos);req(rc==-ENOMEM&&!fail_size&&files[4]->pos==0&&no_window(files[4]));reset_check(files[4]);++r.negative_pass;
#endif
 read_exact(files[4],0,123);req(ready(files[4]));const unsigned char*keep4=files[4]->stream->buffer;
 seek(files[5],160000,SEEK_SET,160000);read_exact(files[5],1,7000);req(ready(files[5]));const unsigned char*keep5=files[5]->stream->buffer;req(keep4!=keep5);
 read_exact(files[4],0,65000);seek(files[5],160020,SEEK_SET,160020);read_exact(files[5],1,257);
 seek(files[5],0,SEEK_SET,0);read_exact(files[5],1,257);
 seek(files[5],13,SEEK_SET,13);read_exact(files[5],1,257);
 read_exact(files[4],0,34000);seek(files[5],-17,SEEK_CUR,253);read_exact(files[5],1,100);
 read_exact(files[4],0,90000);seek(files[5],-2048,SEEK_END,237952);read_exact(files[5],1,4096);read_exact(files[5],1,1);
 seek(files[4],0,SEEK_SET,0);read_exact(files[4],0,cases[0].size,true);req(ready(files[4])&&files[4]->stream->buffer==keep4);reset_check(files[4]);
 req(files[5]->stream->buffer==keep5&&ready(files[5]));for(unsigned i=0;i<N;i++)if(ready(files[i]))++r.window_owners;
 req(r.window_owners==(r.lazy?2u:(unsigned)N));sample(r.after_partial);
 for(unsigned i=0;i<N;i++){req(zip_close(files[i])==0);files[i]=0;++r.closed;}
 req(nodes[0].refs==1&&nodes[1].refs==1&&mount_owner.refs==0);
 vfs_file*stored=zip_open(&nodes[2],_O_RDONLY,0);req(stored&&!VFS_IS_ERR(stored)&&!stored->stream&&entries[2].data==(long)cases[2].data);
 read_exact(stored,2,cases[2].size,true);seek(stored,100,SEEK_SET,100);read_exact(stored,2,321);req(zip_close(stored)==0&&nodes[2].refs==1&&!mount_owner.refs);
 req(r.opened==N&&r.closed==N&&!live_count&&!live_usable&&r.allocs==r.frees&&r.failed_allocs==(r.lazy?2u:0u)&&r.negative_pass==r.failed_allocs);
 z_inflate_global_shutdown();sample(r.closed_sample);r.trim=(uint32_t)dlmalloc_trim(0);sample(r.trimmed);req(!r.trimmed.owners&&!r.trimmed.usable&&r.trim<=1&&r.trimmed.footprint<=r.closed_sample.footprint);
 req(port_xbox_fd_close(fd)==0);DeleteCriticalSection(&archive_owner.lock);req(port_xbox_fd_shutdown());req(RemoveDirectoryA(home)!=0);finish();
}
