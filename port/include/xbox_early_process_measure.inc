// Bounded early process-frame progress markers: original calls only.
// No clock, actor/map identity, pointers, source state, callback or control changes.
#include <stdint.h>
extern "C" unsigned long GetCurrentThreadId(void);
struct early_process_receipt_t {
 uint32_t magic[4],version,size,sequence,status,invalid,owner,limit,
  started,completed,active,phase,edge,priority,id,entered,returned;
};
static_assert(sizeof(early_process_receipt_t)==80,"early process receipt ABI");
extern "C" {__attribute__((aligned(16))) volatile early_process_receipt_t duke_xbox_early_process_receipt={
 {0x454b5544,0x4d485045,0x314c4758,0x54504352},1,sizeof(early_process_receipt_t)
};}
namespace {
enum { EPM_IDLE=0,EPM_SYS_FRAME=1,EPM_CLEANUP=2,EPM_UPDATE=3,EPM_HANDLER=4,
       EPM_SYSTEM=5,EPM_HW_FRAME=6,EPM_MESSAGES=7,EPM_LIMIT=64 };
static uint32_t epm_owner,epm_seq,epm_terminal;
static uint32_t epm_started,epm_completed,epm_active,epm_phase,epm_edge,
 epm_priority,epm_id,epm_entered,epm_returned;
static void epm_bad(unsigned why){__atomic_fetch_or(&duke_xbox_early_process_receipt.invalid,why,__ATOMIC_RELEASE);}
static bool epm_ok(){return !__atomic_load_n(&duke_xbox_early_process_receipt.invalid,__ATOMIC_ACQUIRE);}
static void epm_publish(unsigned status){
 if(epm_seq>=0xfffffffdu){epm_bad(1);return;}
 volatile early_process_receipt_t &r=duke_xbox_early_process_receipt;
 __atomic_store_n(&r.sequence,++epm_seq,__ATOMIC_SEQ_CST);
 r.status=status;r.owner=epm_owner;r.limit=EPM_LIMIT;
 r.started=epm_started;r.completed=epm_completed;r.active=epm_active;
 r.phase=epm_phase;r.edge=epm_edge;r.priority=epm_priority;r.id=epm_id;
 r.entered=epm_entered;r.returned=epm_returned;
 __atomic_store_n(&r.sequence,++epm_seq,__ATOMIC_RELEASE);
}
static bool epm_begin(){
 if(__atomic_load_n(&epm_terminal,__ATOMIC_ACQUIRE)||!epm_ok())return false;
 const uint32_t tid=(uint32_t)GetCurrentThreadId();
 uint32_t owner=__atomic_load_n(&epm_owner,__ATOMIC_ACQUIRE);
 if(!tid){epm_bad(2);return false;}
 if(!owner){__atomic_compare_exchange_n(&epm_owner,&owner,tid,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);owner=__atomic_load_n(&epm_owner,__ATOMIC_ACQUIRE);}
 if(owner!=tid){epm_bad(2);return false;}
 if(epm_active||epm_started!=epm_completed||epm_completed>=EPM_LIMIT||
    epm_entered!=epm_returned){epm_bad(4);return false;}
 ++epm_started;epm_active=1;epm_phase=epm_edge=epm_priority=epm_id=0;
 epm_publish(1);return epm_ok();
}
static void epm_enter(unsigned phase,unsigned priority=0,unsigned id=0){
 if(!epm_ok())return;
 const bool registration=phase>=EPM_UPDATE&&phase<=EPM_SYSTEM;
 if(!epm_active||phase<EPM_SYS_FRAME||phase>EPM_MESSAGES||
    (!registration&&(priority||id))||epm_edge==1||epm_entered!=epm_returned||
    epm_entered==~(uint32_t)0){epm_bad(4);return;}
 ++epm_entered;epm_phase=phase;epm_priority=priority;epm_id=id;epm_edge=1;
 epm_publish(1);
}
static void epm_leave(unsigned phase){
 if(!epm_ok())return;
 if(!epm_active||epm_edge!=1||epm_phase!=phase||
    epm_entered!=epm_returned+1u){epm_bad(4);return;}
 ++epm_returned;epm_edge=2;epm_publish(1);
}
static void epm_finish(bool quit){
 if(!epm_ok())return;
 if(!epm_active||epm_edge!=2||epm_phase!=EPM_MESSAGES||
    epm_entered!=epm_returned||epm_started!=epm_completed+1u){epm_bad(4);return;}
 ++epm_completed;epm_active=epm_phase=epm_edge=epm_priority=epm_id=0;
 const unsigned status=quit?3u:epm_completed==EPM_LIMIT?2u:1u;
 epm_publish(status);
 if(status!=1u)__atomic_store_n(&epm_terminal,1u,__ATOMIC_RELEASE);
}
} // private observer
