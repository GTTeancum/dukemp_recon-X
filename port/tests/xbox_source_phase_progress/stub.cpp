
static unsigned mem_calls;static const volatile source_phase_progress_t *sampling;
#if DUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE
SOURCE_PHASE_DEFINE(phase_server_fixture,0x48535047u)
#endif
extern "C" unsigned long GetCurrentThreadId(void){return 28;}
static unsigned last_pages;
bool port_xbox_memory_info(port_xbox_memory_t *out){
 ++mem_calls;ck(sampling!=0);
 ck(sampling->sequence==2u*(sampling->events+sampling->samples)&&!(sampling->sequence&1));
 out->total_pages=16384;out->available_pages=1u+(mem_calls*173u)%16000u;out->page_bytes=4096;
 last_pages=out->available_pages;return true;
}
static unsigned calls[10],expected[10],trace_live;
static bool check_server;
static uint32_t fixture_depth,fixture_path[16],fixture_enter[16],fixture_leave[16],fixture_events,fixture_samples,fixture_peak,fixture_min;
#if DUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE
static void expect_top(unsigned phase){ck(phase_server_fixture.top==phase&&phase_server_fixture.depth>0);}
#else
static void expect_top(unsigned phase){(void)phase;}
#endif
struct entity_t {
 bool live;
 bool alive(){return live;}
 void handler(){++calls[0];expect_top(3);}
 void s_handler(){++calls[1];expect_top(3);}
 void pin_io(){++calls[2];expect_top(3);}
 void c_handler(){++calls[3];expect_top(7);}
};
struct vptrlist_t {
 struct node_t {node_t*next;void*ptr;};
 node_t*head;
 node_t*get_first(){return head;}
};
struct vprocess_t {void handler(){++calls[4];expect_top(1);}};
enum {NET_FILE=1,NET_ADD_TIME=2};
struct test_interface {void ioctl(int,void*){++calls[5];expect_top(1);}};
static test_interface io;
static test_interface *spawn_get_iface(int){return &io;}
struct port_trace_t {port_trace_t(const char*){++trace_live;}~port_trace_t(){ck(trace_live==1);--trace_live;}};
struct server_t:public vprocess_t {
 bool pending_signal,is_server,flag_2,demo;
 double loc_tdelta,frame_time;
 vptrlist_t active;
 void handler();
 void receive(){++calls[6];
#if DUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE
  ck(phase_server_fixture.top==2||phase_server_fixture.top==5);
#endif
 }
 void send_updates(){++calls[7];expect_top(4);}
 void run_physics(){++calls[8];expect_top(8);ck(trace_live==1);}
};
static void oracle_edge(unsigned phase,bool entering,bool sample){
 ++fixture_events;
 if(entering){fixture_path[fixture_depth++]=phase;++fixture_enter[phase];}
 else {ck(fixture_depth&&fixture_path[fixture_depth-1]==phase);fixture_path[--fixture_depth]=0;++fixture_leave[phase];}
 if(fixture_depth>fixture_peak)fixture_peak=fixture_depth;
 if(sample)++fixture_samples;
}
static void oracle_pair(unsigned p,bool sample=false){oracle_edge(p,true,sample);oracle_edge(p,false,sample);}
static void verify(const volatile source_phase_progress_t&r,unsigned event0,unsigned samples0){
 ck(r.size==296&&r.version==1&&!r.invalid&&r.thread==28);
 ck(r.sequence==2u*(r.events+r.samples)&&r.events==fixture_events&&r.samples==fixture_samples);
 ck(r.depth==fixture_depth&&r.peak_depth==fixture_peak&&r.top==(fixture_depth?fixture_path[fixture_depth-1]:0u));
 ck(r.status==(fixture_depth?1u:2u)&&r.entered-r.returned==fixture_depth&&r.entered+r.returned==r.events);
 unsigned en=0,lv=0;
 for(unsigned p=0;p<16;++p){ck(r.path[p]==fixture_path[p]&&r.enter[p]==fixture_enter[p]&&r.leave[p]==fixture_leave[p]);en+=r.enter[p];lv+=r.leave[p];}
 ck(en==r.entered&&lv==r.returned);
 if(r.samples>samples0){
  ck(r.events>event0&&r.sample_event<=r.events&&r.sample_valid&&!r.sample_errors&&r.total_pages==16384&&r.page_bytes==4096&&r.available_pages==last_pages);
  ck(r.min_available<=r.available_pages&&r.sample_phase>0&&r.sample_edge>=1&&r.sample_edge<=2);
 }
}
