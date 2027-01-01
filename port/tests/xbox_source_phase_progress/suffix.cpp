
static void reset_oracle(){fixture_depth=fixture_events=fixture_samples=fixture_peak=fixture_min=0;
 for(unsigned i=0;i<16;++i)fixture_path[i]=fixture_enter[i]=fixture_leave[i]=0;}
static void synthetic_edge(volatile source_phase_progress_t&r,volatile uint32_t&busy,unsigned phase,bool entering,bool sample){
 const unsigned e0=r.events,s0=r.samples,call0=mem_calls;
 oracle_edge(phase,entering,sample);sampling=&r;source_phase_note(r,busy,phase,entering,sample);
 ck(mem_calls==call0+(sample?1u:0u));verify(r,e0,s0);
 if(sample){
  ck(r.sample_event==r.events&&r.sample_phase==phase&&r.sample_edge==(entering?1u:2u));
  if(!fixture_min||r.available_pages<fixture_min)fixture_min=r.available_pages;
  ck(r.min_available==fixture_min);
 }
}
int main(){
 reset_oracle();
#if DUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE
 sampling=&phase_server_fixture;
#endif
 for(unsigned k=0;k<256;++k){
  server_t s;entity_t e[8];vptrlist_t::node_t nodes[8];
  s.pending_signal=(k%7==0);s.is_server=(k%3!=0);s.flag_2=(k%4!=0);s.demo=(k%5==0);s.loc_tdelta=0.012;s.frame_time=0.031;
  unsigned living=0;
  for(unsigned i=0;i<8;++i){e[i].live=(k+i)%3!=0;living+=e[i].live;nodes[i].ptr=e+i;nodes[i].next=i<7?nodes+i+1:0;}
  s.active.head=nodes;
  const unsigned call0=mem_calls,event0=fixture_events,samples0=fixture_samples;
  oracle_edge(1,true,false);++expected[4];
  if(!s.pending_signal){
   if(s.demo)++expected[5];
   oracle_pair(2);oracle_pair(3);oracle_pair(4);oracle_pair(5);expected[6]+=2;++expected[7];
   expected[0]+=living;expected[1]+=s.is_server?living:0;expected[2]+=living;
   oracle_edge(6,true,true);
   if(s.flag_2)for(unsigned i=0;i<living;++i){oracle_pair(7);++expected[3];}
   oracle_edge(6,false,true);oracle_pair(8,true);++expected[8];
  }
  oracle_edge(1,false,false);
  s.handler();
  ck(trace_live==0);for(unsigned i=0;i<10;++i)ck(calls[i]==expected[i]);
#if DUKEMP_XBOX_SERVER_HANDLER_PHASE_MEASURE
  ck(mem_calls==call0+fixture_samples-samples0);verify(phase_server_fixture,event0,samples0);
#else
  ck(mem_calls==call0);
#endif
 }
 // Independent positive nested source-shaped exploder/spawner phases, one
 // receipt per scope; ordinary recursive nested precache, never a game.
 reset_oracle();volatile source_phase_progress_t nested={{0x454b5544u,0x50535047u,0x314c4758u,0x54504352u},1,296};
 volatile uint32_t busy=0;
 const unsigned started=mem_calls;
 for(unsigned i=0;i<128;++i){
  synthetic_edge(nested,busy,1,true,true);
  for(unsigned k=0;k<(i%9);++k){
   unsigned p=k%2?2u:4u;synthetic_edge(nested,busy,p,true,true);
   if(k%3==0){synthetic_edge(nested,busy,1,true,true);synthetic_edge(nested,busy,2,true,true);synthetic_edge(nested,busy,2,false,true);
    synthetic_edge(nested,busy,3,true,true);synthetic_edge(nested,busy,3,false,true);synthetic_edge(nested,busy,1,false,true);}
   synthetic_edge(nested,busy,p,false,true);synthetic_edge(nested,busy,p+1,true,true);synthetic_edge(nested,busy,p+1,false,true);
  }
  synthetic_edge(nested,busy,1,false,true);
 }
 ck(!nested.depth&&!busy&&nested.peak_depth==4&&nested.samples==mem_calls-started);
 printf("PASS %llu checks server callbacks %u/%u/%u/%u receives%u physics%u nested events%u samples%u peak%u\n",checks,calls[0],calls[1],calls[2],calls[3],calls[6],calls[8],nested.events,nested.samples,nested.peak_depth);
}
