
int main(){
 volatile granny_texture_third_receipt_t &t=duke_granny_texture_third_receipt;
 volatile granny_control_counts_receipt_t &c=duke_granny_control_counts_receipt;
 ck(t.magic[0]==0x454b5544u&&t.magic[1]==0x33544347u&&t.magic[2]==0x314c4758u&&t.magic[3]==0x54504352u);
 ck(t.version==1&&t.size==80&&!t.sequence&&!t.status&&!t.events&&t.bytes_per_expired==132&&!t.invalid);
 ck(c.magic[0]==0x454b5544u&&c.magic[1]==0x43434347u&&c.magic[2]==0x314c4758u&&c.magic[3]==0x54504352u);
 ck(c.version==1&&c.size==112&&!c.sequence&&!c.status&&!c.events&&!c.invalid);
 collection<texture> owner;owner.pending=0;owner.expired=0;
 uint32_t finishes=0,models=0,sequences=0,peak=0;
 for(unsigned cycle=0;cycle<32;++cycle){
  owner.pending=1+cycle%7;
  while(owner.pending){
   --owner.pending;++finishes;note_texture_third(&owner,1);
   ck(t.kind==1&&t.status==1&&!t.invalid&&t.pending==(uint32_t)owner.pending&&t.expired==(uint32_t)owner.expired);
   ck(t.events==finishes+models+sequences&&t.finish_ok==finishes&&t.model_close_ok==models&&t.sequence_close_ok==sequences);
   ck(t.sequence==2*t.events&&t.base_bytes==(uint32_t)owner.expired*132u&&t.max_expired==peak&&t.peak_base_bytes==peak*132u);
  }
  owner.expired+=cycle%5;++models;note_texture_third(&owner,2);
  if((uint32_t)owner.expired>peak)peak=owner.expired;
  ck(t.kind==2&&t.status==1&&!t.invalid&&t.events==finishes+models+sequences&&t.sequence==2*t.events);
  ck(t.finish_ok==finishes&&t.model_close_ok==models&&t.sequence_close_ok==sequences);
  ck(t.expired==(uint32_t)owner.expired&&t.max_expired==peak&&t.base_bytes==t.expired*132u&&t.peak_base_bytes==peak*132u);
  owner.expired+=cycle%3;++sequences;note_texture_third(&owner,3);
  if((uint32_t)owner.expired>peak)peak=owner.expired;
  ck(t.kind==3&&t.status==1&&!t.invalid&&t.events==finishes+models+sequences&&t.sequence==2*t.events);
  ck(t.expired==(uint32_t)owner.expired&&t.max_expired==peak&&t.base_bytes==t.expired*132u&&t.peak_base_bytes==peak*132u);
 }
 const uint32_t trace[10][3]={{0,1,1},{1,1,3},{2,1,4},{1,1,5},{2,1,3},{2,2,2},{1,2,6},{1,1,7},{1,0,7},{1,0,8}};
 uint32_t count[9]={},maxc=0,maxs=0,lastc=0,lasts=0,maxclose=0,zero=0,zpeak=0,events=0;
 for(unsigned cycle=0;cycle<64;++cycle){
  for(unsigned i=0;i<10;++i){
   uint32_t ctrl=trace[i][0],seq=trace[i][1],kind=trace[i][2];
   note_control_counts(ctrl,seq,kind);++count[kind];++events;
   if(ctrl>maxc)maxc=ctrl;if(seq>maxs)maxs=seq;
   if(kind==7){lastc=ctrl;lasts=seq;if(ctrl>maxclose)maxclose=ctrl;if(!seq){++zero;if(ctrl>zpeak)zpeak=ctrl;}}
   ck(c.events==events&&c.sequence==2*events&&c.kind==kind&&c.status==1&&!c.invalid);
   ck(c.open_normal==count[1]&&c.open_invisible==count[2]&&c.create_animation==count[3]&&c.create_pose==count[4]);
   ck(c.release==count[5]&&c.remove==count[6]&&c.close_sequence==count[7]&&c.dtor_begin==count[8]);
   ck(c.controls==ctrl&&c.sequences==seq&&c.peak_controls==maxc&&c.peak_sequences==maxs);
   ck(c.last_close_controls==lastc&&c.last_close_sequences==lasts&&c.peak_close_controls==maxclose);
   ck(c.zero_sequence_closes==zero&&c.peak_controls_when_zero_sequences==zpeak);
  }
 }
 printf("PASS %u synthetic checks texture_events=%u control_events=%u\n",checks,t.events,c.events);
 return 0;
}
