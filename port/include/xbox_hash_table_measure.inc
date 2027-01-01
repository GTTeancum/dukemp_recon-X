// One source-thread owner for both original private hash-table families.
// No key, string, hash value, list node or bucket contents are observed.
#include "xbox_hash_table_measure.h"
#include <stddef.h>
extern size_t port_block_size(void*);
extern "C" unsigned long GetCurrentThreadId(void);
struct hash_measure_bin_t {
    uint32_t live,requested,usable,empty,empty_requested,empty_usable,
        allocs,frees,emptied,reused,empty_freed,peak_usable,peak_empty_usable;
};
struct hash_measure_receipt_t {
    uint32_t magic[4],version,size,sequence,status,invalid,owner_thread,events,
        grows[2],destructs[2],clears[2],dtor_clears[2],last_removes[2],reuses[2],
        live,requested,usable,empty,empty_requested,empty_usable,
        peak_usable,peak_empty_usable,dtor_depth,kinds,levels;
    hash_measure_bin_t bin[2][7];
};
typedef char hash_measure_receipt_size[(sizeof(hash_measure_receipt_t)==864)?1:-1];
extern "C" { __attribute__((aligned(16))) volatile hash_measure_receipt_t duke_xbox_hash_measure_receipt={
    {0x454b5544,0x48534148,0x314c4758,0x54504352},1,sizeof(hash_measure_receipt_t)
};}
static hash_measure_receipt_t htm;
static uint32_t htm_seq,htm_thread;
struct hash_measure_destructor {const void *owner;unsigned kind;};
static hash_measure_destructor htm_dtors[16];
static const uint32_t htm_limit=64u*1024u*1024u;
static void htm_bad(unsigned why){__atomic_fetch_or(&duke_xbox_hash_measure_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool htm_enter(){
    if(__atomic_load_n(&duke_xbox_hash_measure_receipt.invalid,__ATOMIC_ACQUIRE))return false;
    const uint32_t tid=(uint32_t)GetCurrentThreadId();
    if(!tid){htm_bad(1);return false;}
    uint32_t expected=0;
    __atomic_compare_exchange_n(&htm_thread,&expected,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    if(__atomic_load_n(&htm_thread,__ATOMIC_ACQUIRE)!=tid){htm_bad(1);return false;}
    return !__atomic_load_n(&duke_xbox_hash_measure_receipt.invalid,__ATOMIC_ACQUIRE);
}
static void htm_inc(uint32_t &v){if(v==~(uint32_t)0)htm_bad(64);else ++v;}
static bool htm_has_dtor(const hash_measure_snapshot &s){
    for(unsigned i=0;i<htm.dtor_depth;++i)if(htm_dtors[i].owner==s.owner&&htm_dtors[i].kind==s.kind)return true;
    return false;
}
static void htm_publish(){
    uint64_t n=0,r=0,u=0,en=0,er=0,eu=0;
    for(unsigned k=0;k<2;++k)for(unsigned i=0;i<7;++i){
        const hash_measure_bin_t &b=htm.bin[k][i];
        if(b.frees>b.allocs||b.allocs-b.frees!=b.live||b.empty>b.live||
           (uint64_t)b.reused+b.empty_freed>b.emptied||
           (uint64_t)b.emptied-b.reused-b.empty_freed!=b.empty||
           b.empty_requested>b.requested||b.empty_usable>b.usable||
           b.requested>b.usable||b.empty_requested>b.empty_usable)htm_bad(32);
        n+=b.live;r+=b.requested;u+=b.usable;en+=b.empty;er+=b.empty_requested;eu+=b.empty_usable;
    }
    if(n!=htm.live||r!=htm.requested||u!=htm.usable||en!=htm.empty||er!=htm.empty_requested||eu!=htm.empty_usable)htm_bad(32);
    htm_inc(htm.events);htm.owner_thread=htm_thread;htm.kinds=2;htm.levels=7;
    if(htm_seq>=0xfffffffdu){htm_bad(64);return;}
    __atomic_store_n(&duke_xbox_hash_measure_receipt.sequence,++htm_seq,__ATOMIC_SEQ_CST);
    duke_xbox_hash_measure_receipt.status=__atomic_load_n(&duke_xbox_hash_measure_receipt.invalid,__ATOMIC_ACQUIRE)?2u:1u;
    const unsigned char *src=(const unsigned char*)&htm+9u*sizeof(uint32_t);
    volatile unsigned char *dst=(volatile unsigned char*)&duke_xbox_hash_measure_receipt+9u*sizeof(uint32_t);
    for(unsigned i=0;i<sizeof(htm)-9u*sizeof(uint32_t);++i)dst[i]=src[i];
    __atomic_store_n(&duke_xbox_hash_measure_receipt.sequence,++htm_seq,__ATOMIC_RELEASE);
}
extern "C" void duke_hash_measure_capture(hash_measure_snapshot *s,const void *owner,void *base,int level,int keys,int values,unsigned kind){
    memset(s,0,sizeof(*s));
    if(!htm_enter())return;
    if(!owner||kind>=2u||keys<0||values!=keys||
       (base?(level<0||level>=7):(level!=-1||keys))){htm_bad(2);return;}
    s->owner=owner;s->base=base;s->level=level;s->kind=kind;s->keys=(uint32_t)keys;s->values=(uint32_t)values;
    if(base){
        if(hash_bits[level]!=4+2*level){htm_bad(2);return;}
        const uint32_t requested=(1u<<(unsigned)hash_bits[level])*sizeof(void*);
        const size_t usable=port_block_size(base); // existing actual live allocation base
        if(usable<requested||usable>htm_limit){htm_bad(2);return;}
        s->requested=requested;s->usable=(uint32_t)usable;
    }
    s->valid=1;
}
static bool htm_add_live(const hash_measure_snapshot &s){
    if(!s.base){htm_bad(4);return false;}
    hash_measure_bin_t &b=htm.bin[s.kind][s.level];
    if(s.requested>htm_limit-htm.requested||s.usable>htm_limit-htm.usable){htm_bad(8);return false;}
    htm_inc(b.live);htm_inc(b.allocs);b.requested+=s.requested;b.usable+=s.usable;
    htm_inc(htm.live);htm.requested+=s.requested;htm.usable+=s.usable;
    if(b.usable>b.peak_usable)b.peak_usable=b.usable;
    if(htm.usable>htm.peak_usable)htm.peak_usable=htm.usable;
    return true;
}
static bool htm_drop_empty(const hash_measure_snapshot &s,bool reuse){
    hash_measure_bin_t &b=htm.bin[s.kind][s.level];
    if(!b.empty||!htm.empty||b.empty_requested<s.requested||htm.empty_requested<s.requested||
       b.empty_usable<s.usable||htm.empty_usable<s.usable){htm_bad(8);return false;}
    --b.empty;--htm.empty;b.empty_requested-=s.requested;htm.empty_requested-=s.requested;
    b.empty_usable-=s.usable;htm.empty_usable-=s.usable;
    if(reuse)htm_inc(b.reused);else htm_inc(b.empty_freed);
    return true;
}
static bool htm_drop_live(const hash_measure_snapshot &s,bool was_empty){
    hash_measure_bin_t &b=htm.bin[s.kind][s.level];
    if(!b.live||!htm.live||b.requested<s.requested||htm.requested<s.requested||
       b.usable<s.usable||htm.usable<s.usable){htm_bad(8);return false;}
    if(was_empty&&!htm_drop_empty(s,false))return false;
    --b.live;--htm.live;b.requested-=s.requested;htm.requested-=s.requested;
    b.usable-=s.usable;htm.usable-=s.usable;htm_inc(b.frees);
    return true;
}
static bool htm_add_empty(const hash_measure_snapshot &s){
    hash_measure_bin_t &b=htm.bin[s.kind][s.level];
    if(b.empty>=b.live||htm.empty>=htm.live||s.requested>b.requested-b.empty_requested||
       s.usable>b.usable-b.empty_usable||s.requested>htm.requested-htm.empty_requested||
       s.usable>htm.usable-htm.empty_usable){htm_bad(8);return false;}
    htm_inc(b.empty);htm_inc(htm.empty);htm_inc(b.emptied);
    b.empty_requested+=s.requested;htm.empty_requested+=s.requested;b.empty_usable+=s.usable;htm.empty_usable+=s.usable;
    if(b.empty_usable>b.peak_empty_usable)b.peak_empty_usable=b.empty_usable;
    if(htm.empty_usable>htm.peak_empty_usable)htm.peak_empty_usable=htm.empty_usable;
    return true;
}
extern "C" void duke_hash_measure_grow(const hash_measure_snapshot *a,const hash_measure_snapshot *b){
    if(!a->valid||!b->valid||!htm_enter())return;
    if(a->owner!=b->owner||a->kind!=b->kind||b->level!=a->level+1||a->keys!=b->keys||!b->base||
       (a->base&&!a->keys)||htm_has_dtor(*a)){htm_bad(4);htm_publish();return;}
    // Original grow has returned: the previous owner was actually freed,
    // then the new table initialized. First growth within put is NOT retained empty.
    if((!a->base||htm_drop_live(*a,false))&&htm_add_live(*b))htm_inc(htm.grows[a->kind]);
    htm_publish();
}
extern "C" void duke_hash_measure_dtor_begin(const hash_measure_snapshot *s){
    if(!s->valid||!htm_enter())return;
    if(htm.dtor_depth>=16u||htm_has_dtor(*s)){htm_bad(16);htm_publish();return;}
    hash_measure_destructor &d=htm_dtors[htm.dtor_depth++];d.owner=s->owner;d.kind=s->kind;
}
extern "C" void duke_hash_measure_dtor_end(const hash_measure_snapshot *s,void *base,int keys,int values){
    if(!s->valid||!htm_enter())return;
    if(!htm.dtor_depth||htm_dtors[htm.dtor_depth-1].owner!=s->owner||
       htm_dtors[htm.dtor_depth-1].kind!=s->kind||base||keys||values){htm_bad(16);htm_publish();return;}
    --htm.dtor_depth;htm_dtors[htm.dtor_depth].owner=0;
    // Called only after original clear/free and table nulling returned.
    if(!s->base||htm_drop_live(*s,!s->keys))htm_inc(htm.destructs[s->kind]);
    htm_publish();
}
extern "C" void duke_hash_measure_empty(const hash_measure_snapshot *s,void *base,int level,int keys,int values,unsigned removal){
    if(!s->valid||!htm_enter())return;
    if(base!=s->base||level!=s->level||keys||values||removal>1u||
       (removal&&(!s->base||s->keys!=1u))){htm_bad(4);htm_publish();return;}
    const bool dtor=htm_has_dtor(*s);
    if(removal){if(dtor)htm_bad(4);else htm_inc(htm.last_removes[s->kind]);}
    else if(dtor)htm_inc(htm.dtor_clears[s->kind]);else htm_inc(htm.clears[s->kind]);
    // Do not classify an immediate destructor's internal clear as retained.
    if(!dtor&&s->base&&s->keys)htm_add_empty(*s);
    htm_publish();
}
extern "C" void duke_hash_measure_reuse(const hash_measure_snapshot *s,void *base,int level,int keys,int values){
    if(!s->valid||!htm_enter())return;
    if(!s->base||s->keys||base!=s->base||level!=s->level||keys!=1||values!=keys||htm_has_dtor(*s)){
        htm_bad(4);htm_publish();return;
    }
    if(htm_drop_empty(*s,true))htm_inc(htm.reuses[s->kind]);
    htm_publish();
}
