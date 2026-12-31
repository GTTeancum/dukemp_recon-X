// Synthetic source colors only; no game, framebuffer, or guest.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "xbox_thumbnail_fenced.h"
namespace {
enum{RB=640*3,OB=128*64*3,G=16};
static unsigned char row[RB+2*G],out[OB+2*G];
static unsigned cases,bytes,guard_checks,snapshots,fences,rows,read_attempts;
static const port_thumbnail_frame expected={0x1000,640,480,2560};
struct context {
    unsigned variant,phase,snap,wait,read,success,failed_snapshot,changed_snapshot;
    unsigned fail_row;
    bool fail_fence;
};
static unsigned char pixel(unsigned x,unsigned y,unsigned c,unsigned phase) {
    return (unsigned char)(x*19u+y*31u+c*53u+phase*47u+(x^y)*9u+(x*y)%37u);
}
static bool snapshot(void *p,port_thumbnail_frame *f) {
    auto &c=*(context*)p;
    ++c.snap;++snapshots;
    assert(c.snap<=3);
    if(c.snap==1)assert(!c.wait&&!c.read);
    if(c.snap==2)assert(c.wait==1&&!c.read);
    if(c.snap==3)assert(c.wait==1&&!c.fail_fence&&c.read);
    if(c.failed_snapshot==c.snap)return false;
    *f=expected;
    if(c.changed_snapshot==c.snap) {
        switch(c.variant%4) {
        case 0:f->address+=4096;break;
        case 1:--f->width;break;
        case 2:--f->height;break;
        default:f->pitch+=4;break;
        }
    }
    return true;
}
static bool fence(void *p) {
    auto &c=*(context*)p;assert(c.snap==1&&!c.wait&&!c.read);
    ++c.wait;++fences;return !c.fail_fence;
}
static bool read(void *p,unsigned y,unsigned char *dst,size_t n) {
    auto&c=*(context*)p;
    assert(c.snap==2&&c.wait==1&&!c.fail_fence&&n==RB&&y==c.read*15/2&&y<480);
    ++c.read;++read_attempts;
    if(c.read==c.fail_row)return false;
    for(unsigned x=0;x<640;++x)for(unsigned k=0;k<3;++k)
        dst[x*3+k]=pixel(x,y,k,c.phase);
    ++c.success;++rows;return true;
}
const port_thumbnail_ops ops={snapshot,fence,read};
static void init() {memset(row,0xa7,sizeof(row));memset(out,0xc9,sizeof(out));}
static void check_guards() {
    for(unsigned i=0;i<G;++i) {
        assert(row[i]==0xa7&&row[RB+G+i]==0xa7&&out[i]==0xc9&&out[OB+G+i]==0xc9);
        guard_checks+=4;
    }
}
static void check_output(const context &c) {
    for(unsigned y=0;y<64;++y)for(unsigned x=0;x<128;++x)for(unsigned k=0;k<3;++k) {
        const unsigned n=(y*128+x)*3+k;
        if(y<c.success)assert(out[G+n]==pixel(x*5,y*15/2,k,c.phase));
        else assert(out[G+n]==0xc9);
        ++bytes;
    }
    check_guards();
}
static context fresh(unsigned phase=0) {context c={};c.phase=phase;return c;}
static void run(context c,port_thumbnail_result want,unsigned ns,unsigned nf,unsigned nr,unsigned succ) {
    init();
    auto got=port_thumbnail_fenced_capture(expected,ops,&c,row+G,RB,out+G,OB);
    assert(got==want&&c.snap==ns&&c.wait==nf&&c.read==nr&&c.success==succ);
    check_output(c);++cases;
}
static void reject(port_thumbnail_frame f,port_thumbnail_ops op,unsigned char *r,size_t rb,unsigned char *o,size_t ob) {
    init();auto c=fresh();
    assert(port_thumbnail_fenced_capture(f,op,&c,r,rb,o,ob)==PORT_THUMBNAIL_UNSUPPORTED);
    assert(!c.snap&&!c.wait&&!c.read&&!c.success);
    check_output(c);++cases;
}
}
int main(){
    for(unsigned p=0;p<8;++p)run(fresh(p),PORT_THUMBNAIL_COMPLETE,3,1,64,64);
    for(unsigned n=1;n<=3;++n){
        auto c=fresh(n);c.failed_snapshot=n;
        run(c,PORT_THUMBNAIL_OWNER_CHANGED,n,n>1?1u:0u,n==3?64u:0u,n==3?64u:0u);
        for(unsigned v=0;v<4;++v){c=fresh(n+v);c.changed_snapshot=n;c.variant=v;
            run(c,PORT_THUMBNAIL_OWNER_CHANGED,n,n>1?1u:0u,n==3?64u:0u,n==3?64u:0u);}
    }
    auto c=fresh();c.fail_fence=true;
    run(c,PORT_THUMBNAIL_READ_FAILED,2,1,0,0);
    c.changed_snapshot=2;run(c,PORT_THUMBNAIL_OWNER_CHANGED,2,1,0,0);
    const unsigned failures[]={1u,4u,64u};
    for(unsigned n: failures){
        c=fresh(n);c.fail_row=n;run(c,PORT_THUMBNAIL_READ_FAILED,3,1,n,n-1);
        c.changed_snapshot=3;run(c,PORT_THUMBNAIL_OWNER_CHANGED,3,1,n,n-1);
    }
    port_thumbnail_frame f=expected;f.address=0;
    reject(f,ops,row+G,RB,out+G,OB);
    f=expected;f.width=639;reject(f,ops,row+G,RB,out+G,OB);
    f=expected;f.height=479;reject(f,ops,row+G,RB,out+G,OB);
    f=expected;f.pitch=2556;reject(f,ops,row+G,RB,out+G,OB);
    auto op=ops;op.snapshot=nullptr;reject(expected,op,row+G,RB,out+G,OB);
    op=ops;op.fence=nullptr;reject(expected,op,row+G,RB,out+G,OB);
    op=ops;op.row=nullptr;reject(expected,op,row+G,RB,out+G,OB);
    reject(expected,ops,nullptr,RB,out+G,OB);reject(expected,ops,row+G,RB,nullptr,OB);
    reject(expected,ops,row+G,RB-1,out+G,OB);reject(expected,ops,row+G,RB,out+G,OB-1);
    reject(expected,ops,out+G,RB,out+G,OB);
    reject(expected,ops,out+G+OB-RB,RB,out+G,OB);
    reject(expected,ops,(unsigned char*)(UINTPTR_MAX-8u),RB,out+G,OB);
    reject(expected,ops,row+G,RB,(unsigned char*)(UINTPTR_MAX-8u),OB);
    printf("PASS %u cases, %u exact bytes, %u guard checks, %u snapshots, %u fences, %u/%u rows\n",
      cases,bytes,guard_checks,snapshots,fences,rows,read_attempts);
}
