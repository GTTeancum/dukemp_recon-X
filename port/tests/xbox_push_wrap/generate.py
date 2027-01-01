from pathlib import Path
import hashlib,sys
if len(sys.argv)==4 and sys.argv[1]=="--display":
 source,out=map(Path,sys.argv[2:])
 s=source.read_text()
 assert hashlib.sha256(s.encode()).hexdigest() in ("37e2bd6fb0e7751af99624bbf413adf8b0ef6f0a30b0f9d0f0078dc4bd5979cf","834eb6d7714de78dfff38dd1dd4fac3d61500673c989b16273e29fa64412b2d6")
 a='    static_assert(DUKEMP_XBOX_PBKIT_PUSH_KIB == 256, "only qualified push-buffer candidate");\n    pb_size(DUKEMP_XBOX_PBKIT_PUSH_KIB * 1024u);'
 assert s.count(a)==1
 s=s.replace(a,'    static_assert(DUKEMP_XBOX_PBKIT_PUSH_KIB == 128, "explicit wrapped push-buffer candidate");\n    pb_size((width==640&&height==480 ? 128u : 256u) * 1024u);',1)
 out.write_text(s)
 print(hashlib.sha256(s.encode()).hexdigest(),len(s))
 raise SystemExit(0)
if len(sys.argv)!=3: raise SystemExit("usage: generate.py INPUT OUTPUT | --display INPUT OUTPUT")
source,out=map(Path,sys.argv[1:])
s=source.read_text()
assert hashlib.sha256(s.encode()).hexdigest()=="89e10be1d15b914e5875ba38d1ce80b7e91800d1bd7f08026ff49e24d01b547f"
def once(a,b):
 global s
 assert s.count(a)==1,(a,s.count(a))
 s=s.replace(a,b,1)
a="static  uint32_t        *pb_Put=NULL;   //where next command+params are to be written\n"
once(a,a+'''/* Optional 128KiB closed CPU-block wrap, exact DMA command ownership. */
struct duke_pbkit_wrap_note_t {
 uint32_t magic[4],version,size,sequence,status,epoch,nominal,
 blocks,bytes_lo,bytes_hi,attempts,old_matches,head_matches,failures,max_block,peak_end,
 last_old_offset,last_old_get_offset,last_head_get_offset,open,hold;
};
_Static_assert(sizeof(struct duke_pbkit_wrap_note_t)==96,"wrap note ABI");
__attribute__((aligned(16))) volatile struct duke_pbkit_wrap_note_t duke_pbkit_wrap_note={
 .magic={0x454b5544,0x50415257,0x314b4250,0x54504352},.version=1,
 .size=sizeof(struct duke_pbkit_wrap_note_t)
};
static struct duke_pbkit_wrap_note_t w;
static uint32_t w_seq;
static uint32_t *w_start;
static void w_publish(void){
 __atomic_store_n(&duke_pbkit_wrap_note.sequence,++w_seq,__ATOMIC_SEQ_CST);
 const unsigned char *s=(const unsigned char*)&w+7u*4u;
 volatile unsigned char *d=(volatile unsigned char*)&duke_pbkit_wrap_note+7u*4u;
 for(unsigned i=0;i<sizeof(w)-7u*4u;++i)d[i]=s[i];
 __atomic_store_n(&duke_pbkit_wrap_note.sequence,++w_seq,__ATOMIC_RELEASE);
}
void duke_pbkit_wrap_snapshot(void){w_publish();}
static void w_open_epoch(void){
 uint32_t e=w.epoch+1u;memset(&w,0,sizeof(w));w.epoch=e;w.nominal=pb_Size;w.status=1;w_start=NULL;w_publish();
}
static __attribute__((noreturn)) void w_fail(unsigned why){
 ++w.failures;w.status=2;w.hold=why;w_publish();abort();__builtin_unreachable();
}
''')
a='void pb_reset(void)\n{\n'
once(a,'''static int w_active(void){return pb_Size==128u*1024u;}
static uint32_t w_offset(const uint32_t *p){
 uint32_t o=0;if(!duke_push_offset(p,&o)||o>pb_Size)w_fail(1);return o;
}
static uint32_t w_wait_get(uint32_t target){
 if(!pb_DmaUserAddr||!pb_Head||!pb_VBlankEvent)w_fail(2);
 uint32_t base=(uint32_t)(uintptr_t)pb_Head&0x03ffffffu;
 if(base>0x04000000u-pb_Size-8192u||target>pb_Size)w_fail(3);
 for(unsigned i=0;i<64;++i){
  DWORD get=*(pb_DmaUserAddr+0x44/4);
  if(get>=0x04000000u||(get&3u)||get<base||get>base+pb_Size+8192u)w_fail(4);
  if(get==base+target)return get-base;
  LARGE_INTEGER t;t.QuadPart=-200000;(void)NtWaitForSingleObject(pb_VBlankEvent,FALSE,&t);
 }
 w_fail(5);
}
static void w_wrap(uint32_t old){
 if(w.open||!old||old>pb_Size||((uintptr_t)pb_Put>(uintptr_t)pb_Head+pb_Size+8188u))w_fail(6);
 ++w.attempts;w.last_old_offset=old;w_publish();
 w.last_old_get_offset=w_wait_get(old);++w.old_matches;
 *(pb_Put)=(((DWORD)pb_Head)&0x0FFFFFFF)+1;
 pb_Put=pb_Head;pb_start();
 w.last_head_get_offset=w_wait_get(0);++w.head_matches;w_publish();
}
static void w_begin(void){
 if(w.open)w_fail(7);
 uint32_t off=w_offset(pb_Put);
 if(w_active()){
  if(off>pb_Size-8192u){w_wrap(off);off=w_offset(pb_Put);}
  else if(!off){(void)w_wait_get(0);}
  if(off>pb_Size-8192u)w_fail(8);
 }
 w_start=pb_Put;w.open=1;
}
static void w_end(uint32_t *pEnd){
 if(!w.open||w_start!=pb_Put)w_fail(9);
 uint32_t a=w_offset(w_start),b=w_offset(pEnd);
 if(b<a||b-a>8192u)w_fail(10);
 uint32_t z=b-a,lo=w.bytes_lo;w.bytes_lo+=z;if(w.bytes_lo<lo)++w.bytes_hi;
 ++w.blocks;if(z>w.max_block)w.max_block=z;if(b>w.peak_end)w.peak_end=b;
 w.open=0;w_start=NULL;
 if(!(w.blocks&63u))w_publish();
}
'''+a+'    if(w.open)w_fail(11);\n')
once('    duke_push_reset(before);\n}','    duke_push_reset(before);\n    w_publish();\n}')
once('uint32_t *pb_begin(void)\n{\n','uint32_t *pb_begin(void)\n{\n    w_begin();\n')
once('    duke_push_end(pEnd);\n    pb_Put=pEnd;','    w_end(pEnd);\n    duke_push_end(pEnd);\n    pb_Put=pEnd;')
once('    duke_push_open();\n','    duke_push_open();\n    w_open_epoch();\n')
a='void pb_push_to(DWORD subchannel, uint32_t *p, DWORD command, DWORD nparam)\n{\n'
once(a,a+'''    if(w_active()){
      if(!w.open||!w_start)w_fail(12);
      uint32_t a=w_offset(w_start),o=w_offset(p);
      if(o<a||o-a>8192u||nparam>2047u||nparam+1u>(8192u-(o-a))/4u||nparam+1u>(pb_Size-o)/4u)w_fail(13);
    }
''')
out.write_text(s)
print(hashlib.sha256(s.encode()).hexdigest(),len(s))
