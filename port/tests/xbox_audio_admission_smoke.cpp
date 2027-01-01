#include <stdint.h>
#include <cstdio>
#include "xbox_audio_admission.h"
static unsigned checks;
static bool ck(bool ok){if(ok)++checks;return ok;}
int main(){
 port_xbox_audio_admission_receipt_t r={};
 for(uint32_t why=1;why<=6;++why){
  port_xbox_audio_admission_record(r,28,why);
  if(!ck(r.sequence==why*2&&r.owner_tid==28&&r.returns==why&&!r.omitted&&r.last_status==why))return 1;
  for(uint32_t j=0;j<6;++j)if(!ck(r.counts[j]==(j<why?1u:0u)))return 2;
  if(!ck(r.last_failure==(why<6?why:5u)&&r.last_failure_return==(why<6?why:5u)))return 3;
 }
 port_xbox_audio_admission_record(r,96,AUDIO_ADMISSION_SOUND_QUEUED);
 if(!ck(r.omitted==1&&r.sequence==12&&r.returns==6&&r.counts[5]==1&&r.owner_tid==28))return 4;
 port_xbox_audio_admission_record(r,28,AUDIO_ADMISSION_SOUND_QUEUED);
 if(!ck(r.omitted==1&&r.sequence==14&&r.returns==7&&r.counts[5]==2&&r.last_failure==5&&r.last_failure_return==5))return 5;
 port_xbox_audio_admission_receipt_t invalid={};
 port_xbox_audio_admission_record(invalid,0,1);
 port_xbox_audio_admission_record(invalid,28,0);
 port_xbox_audio_admission_record(invalid,28,7);
 if(!ck(invalid.omitted==1&&invalid.sequence==0&&invalid.returns==0&&invalid.owner_tid==0))return 6;
 for(unsigned kind=0;kind<4;++kind){
  port_xbox_audio_admission_receipt_t edge={};edge.owner_tid=28;
  if(kind==0)edge.sequence=UINT32_MAX-1u;
  if(kind==1)edge.sequence=1;
  if(kind==2)edge.returns=UINT32_MAX;
  if(kind==3)edge.counts[0]=UINT32_MAX;
  uint32_t seq=edge.sequence,n=edge.returns,c=edge.counts[0];
  port_xbox_audio_admission_record(edge,28,1);
  if(!ck(edge.omitted==1&&edge.sequence==seq&&edge.returns==n&&edge.counts[0]==c&&edge.last_status==0))return 7;
 }
 std::printf("PASS %u exact admission-record checks (metadata only)\n",checks);
}
