
int main(int argc,char**argv){
 quit_frame=argc>1?(unsigned)atoi(argv[1]):80;
 ck(quit_frame>0&&quit_frame<=80);
 vprocess_t p[5]={{0,PS_alive,GSIG_kill,0,9,"fixture"},{0,PS_alive,GSIG_none,0,0,"fixture"},
  {0,PS_alive,GSIG_none,99,0,"fixture"},{0,PS_sleeping,GSIG_none,~0u-1u,1,"fixture"},
  {0,PS_alive,GSIG_none,~0u,0,"fixture"}};
 vdatalist_t::node_t nodes[5]={};for(unsigned j=0;j<5;++j){nodes[j].next=j<4?&nodes[j+1]:0;nodes[j].entry.proc=&p[j];nodes[j].entry.id=p[j].want_id;nodes[j].entry.priority=p[j].pri;}
 process_list.first=nodes;
 unsigned result=0;
 for(fixture_frame=1;fixture_frame<=quit_frame;++fixture_frame){
  first_calls=peek_calls=0;result=process_frame();
  ck(first_calls==2);ck(result==(fixture_frame==quit_frame?0u:4u));
  if(!result){finished_frame(true);break;}
 }
 ck(fixture_frame==quit_frame&&result==0&&removed==1);
 const unsigned observed=quit_frame<64?quit_frame:64;
 ck(original_calls[1]==quit_frame&&original_calls[2]==quit_frame);
 ck(original_calls[3]==3u*quit_frame&&original_calls[4]==3u*quit_frame&&original_calls[5]==4u*quit_frame);
 ck(original_calls[6]==quit_frame&&original_calls[7]==quit_frame);
 ck(original_other==3u*(quit_frame-1u)&&marker_entries==14u*observed);
#if defined(DUKEMP_XBOX_EARLY_PROCESS_MEASURE) && DUKEMP_XBOX_EARLY_PROCESS_MEASURE
 ck(thread_calls>=observed);const volatile early_process_receipt_t&r=duke_xbox_early_process_receipt;
 ck(r.sequence==60u*observed);
 printf("PASS %u normal%u quit1 tracked%u phase%u seq%u terminal%u hash%016llx thread%u QPC%u QPF%u\n",checks,quit_frame-1,observed,r.entered,r.sequence,r.status,(unsigned long long)original_hash,thread_calls,qpc_calls,qpf_calls);
#else
 printf("PASS %u normal%u quit1 hash%016llx thread%u QPC%u QPF%u\n",checks,quit_frame-1,(unsigned long long)original_hash,thread_calls,qpc_calls,qpf_calls);
#endif
}
