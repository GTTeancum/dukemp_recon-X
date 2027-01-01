
static unsigned checks,fixture_frame,quit_frame,first_calls,peek_calls,removed,marker_entries;
static uint64_t original_hash;
static unsigned original_calls[8],original_other;
static void ck(bool y){++checks;if(!y){printf("HOLD %u frame%u\n",checks,fixture_frame);abort();}}
static bool tracking(){return fixture_frame<=64;}
static void original_event(unsigned k,unsigned pri=0,unsigned id=0){
 ++original_calls[k];original_hash=original_hash*UINT64_C(0x9e3779b185ebca87)+(uint64_t)k*117u+pri+(uint64_t)id*17u;
 if(tracking())++marker_entries;
#if defined(DUKEMP_XBOX_EARLY_PROCESS_MEASURE) && DUKEMP_XBOX_EARLY_PROCESS_MEASURE
 const volatile early_process_receipt_t&r=duke_xbox_early_process_receipt;
 if(tracking()){
  ck(r.magic[0]==0x454b5544&&r.magic[1]==0x4d485045&&r.magic[2]==0x314c4758&&r.magic[3]==0x54504352);
  ck(r.version==1&&r.size==80&&r.sequence&&!(r.sequence&1)&&r.status==1&&!r.invalid&&r.owner==28&&r.limit==64);
  ck(r.started==fixture_frame&&r.completed==fixture_frame-1&&r.active==1&&r.phase==k&&r.edge==1);
  ck(r.priority==pri&&r.id==id&&r.entered==marker_entries&&r.returned+1==r.entered);
  ck(r.sequence==2u*(r.started+r.completed+r.entered+r.returned));
 }else ck(r.status==2&&r.started==64&&r.completed==64&&!r.active&&!r.invalid);
#endif
}
static void after_cleanup(){
#if defined(DUKEMP_XBOX_EARLY_PROCESS_MEASURE) && DUKEMP_XBOX_EARLY_PROCESS_MEASURE
 if(tracking()){
  const volatile early_process_receipt_t&r=duke_xbox_early_process_receipt;
  ck(r.status==1&&r.phase==2&&r.edge==2&&r.active&&r.entered==r.returned&&r.entered==marker_entries);
 }
#endif
}
static void finished_frame(bool quit){
#if defined(DUKEMP_XBOX_EARLY_PROCESS_MEASURE) && DUKEMP_XBOX_EARLY_PROCESS_MEASURE
 const volatile early_process_receipt_t&r=duke_xbox_early_process_receipt;
 const unsigned done=fixture_frame<64?fixture_frame:64;
 ck(r.started==done&&r.completed==done&&r.active==0&&r.phase==0&&r.edge==0&&!r.priority&&!r.id);
 ck(r.entered==marker_entries&&r.entered==r.returned&&!r.invalid);
 ck(r.status==(done==64?2u:quit?3u:1u)&&r.sequence==2u*(r.started+r.completed+r.entered+r.returned));
#endif
}
enum {PS_alive,PS_sleeping};enum {GSIG_none,GSIG_term,GSIG_kill};enum {PT_WORK};
struct port_trace_t {port_trace_t(const char*,int=0,unsigned=0){}};
static unsigned port_ms(){return 0;}
struct MSG {unsigned message;};enum {WM_QUIT=0x12,PM_REMOVE=1};
static void sys_frame(){original_event(1);}
static float sys_get_lastdelta(){return .016f;}
struct vprocess_t {
 unsigned id,state,pending_signal,pri,want_id;const char*name;
 void update(float){ck(id==want_id);original_event(3,pri,want_id);}
 void handler(){ck(id==want_id);original_event(4,pri,want_id);}
 void system(){ck(id==want_id);original_event(5,pri,want_id);}
};
struct proc_entry_t {vprocess_t *proc;unsigned id,priority;};
struct vdatalist_t{
 struct node_t {node_t*next;proc_entry_t entry;};
 node_t*first;
 node_t*get_first(){if(++first_calls==1)original_event(2);else{ck(first_calls==2);after_cleanup();}return first;}
 node_t*get_next(node_t*n){return n->next;}
 int get_count(){finished_frame(false);int n=0;for(node_t*p=first;p;p=p->next)++n;return n;}
};
static vdatalist_t process_list;
static proc_entry_t*get_entry(vdatalist_t::node_t*n){return &n->entry;}
static void process_remove(vprocess_t*p){
 ck(p->pending_signal==GSIG_kill);vdatalist_t::node_t**q=&process_list.first;
 while(*q&&(*q)->entry.proc!=p)q=&(*q)->next;
 ck(*q!=0);*q=(*q)->next;++removed;
}
static void hw_frame(){original_event(6);}
static bool PeekMessage(MSG*m,int,int,int,int){
 if(++peek_calls==1){original_event(7);m->message=fixture_frame==quit_frame?WM_QUIT:1;return true;}
 ck(peek_calls==2);return false;
}
static void TranslateMessage(MSG*){++original_other;}
static void DispatchMessage(MSG*){++original_other;}
static bool inp_active=true;static int inp_get_mouse_state(){return 1;}
static void inp_cursor_reset_lazy(){++original_other;}
