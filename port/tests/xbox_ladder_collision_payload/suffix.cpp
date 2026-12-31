
 return desc;
}
struct Expected { float time; entity_t*entity; unsigned material; };
static void verify(fixture_player*p,const Expected*want,unsigned n){
 ++queries;vdatalist_t &l=p->server->history.list;
 CK(l.get_count()==n&&live==n);
 colldesc_t *d=first(p);
 if(!n){CK(!d&&!l.get_first()&&!l.get_last());return;}
 CK(l.get_first()&&d==vdatalist_t::get_data(l.get_first()));
 CK(d->entity==want[0].entity&&d->time==want[0].time&&d->material_idx==want[0].material);
 vdatalist_t::node_t *prev=0,*node=l.get_first();
 for(unsigned i=0;i<n;++i){
  CK(node&&l.get_prev(node)==prev);
  const colldesc_t*data=(const colldesc_t*)vdatalist_t::get_data(node);
  CK(data->time==want[i].time&&data->entity==want[i].entity&&data->material_idx==want[i].material&&!data->field_54);
  prev=node;node=l.get_next(node);
 }
 CK(!node&&prev==l.get_last());
}
static void one(unsigned len,unsigned pattern,bool replace){
 CK(!live);fixture_server s;fixture_player p={&s};Expected expected[6];unsigned n=0;
 entity_t owners_local[6];
 verify(&p,expected,n);
 for(unsigned i=0;i<len;++i){
  owners_local[i].token=i+1;
  colldesc_t desc;desc.time=(float)(pattern%3);pattern/=3;
  desc.entity=(i%3==0)?0:&owners_local[i];desc.material_idx=(unsigned short)(31+i);
  desc.field_54=true;
  unsigned k=0;
  if(replace){while(n&&expected[n-1].time>desc.time)--n;k=n;}
  else {while(k<n&&expected[k].time<=desc.time)++k;for(unsigned j=n;j>k;--j)expected[j]=expected[j-1];}
  expected[k].time=desc.time;expected[k].entity=desc.entity;expected[k].material=desc.material_idx;++n;
  s.history.add(&desc,replace);++adds;verify(&p,expected,n);
 }
 s.history.clear();verify(&p,expected,0);CK(!live);++cases;
}
int main(){
 unsigned patterns=1;
 for(unsigned n=0;n<=6;++n){for(unsigned i=0;i<patterns;++i){one(n,i,false);one(n,i,true);}patterns*=3;}
 CK(cases==2186&&adds==12030&&removes==adds&&!live);
 ladder_payload_receipt[5]=checks;ladder_payload_receipt[6]=cases;ladder_payload_receipt[7]=adds;ladder_payload_receipt[8]=removes;ladder_payload_receipt[9]=queries;ladder_payload_receipt[10]=sizeof(colldesc_t);ladder_payload_receipt[4]=1;
 printf("ladder collision payload PASS %u checks %u cases %u adds %u removals %u queries %u typed bytes\n",checks,cases,adds,removes,queries,(unsigned)sizeof(colldesc_t));
#ifdef NXDK
 for(;;)Sleep(1000);
#endif
 return 0;
}
