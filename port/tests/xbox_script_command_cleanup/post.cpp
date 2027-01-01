
typedef char width_is_48[sizeof(script_command_t)==48?1:-1];
void *script_command_t::operator new(size_t n) {
 unsigned id=pending_payload;CK(n==48&&id&&id<=Max&&!payloads[id]);pending_payload=0;
 void *p=malloc(n);CK(p);payloads[id]=p;++alloc_payload;return p;
}
void script_command_t::operator delete(void *p) {
 unsigned id=1;while(id<=Max&&payloads[id]!=p)++id;CK(p&&id<=Max&&!nodes[id]);
 payloads[id]=0;++free_payload;record('D',id);::free(p);
}
static void corrected_cleanup(vptrlist_t &commands) {
 while (commands.get_first())
  delete (script_command_t *)commands.remove_first();
}
static void one(unsigned n,unsigned mask) {
 bmem_manager mm; vptrlist_t commands(&mm);
 vptrlist_t::node_t *owned[Max+1]={0};
 event_n=0;CK(!commands.get_count()&&!commands.get_first()&&!commands.get_last());
 for(unsigned id=1;id<=n;++id) {
   CK(!payloads[id]&&!nodes[id]);pending_payload=id;
   script_command_t *p=new script_command_t;
   CK(!p->triggered&&!p->anim&&!p->finished&&p->track_time==0&&p->track_point==0&&p->track_step==1&&p->track_speed==0);
   p->index=(int)id;p->start=(float)id;p->anim=id+100u;
   p->triggered=(id%2)!=0;p->finished=(id%3)==0;
   p->start_pos.data[0]=(float)id;p->start_pos.data[1]=0;p->start_pos.data[2]=1;
   pending_node=id;owned[id]=commands.append(p);CK(owned[id]==nodes[id]);
 }
 CK(commands.get_count()==n);
 unsigned expected_prior=0;
 for(unsigned id=1;id<=n;++id)if(mask&(1u<<(id-1))) {
   script_command_t *p=(script_command_t*)vptrlist_t::get_ptr(owned[id]);
   CK(p==payloads[id]&&p->index==(int)id);
   commands.remove_pos(owned[id]);delete p;++prior;++expected_prior;
 }
 CK(commands.get_count()==n-expected_prior&&event_n==2*expected_prior);
 vptrlist_t::node_t *node=commands.get_first(),*prev=0;
 for(unsigned id=1;id<=n;++id){
   if(mask&(1u<<(id-1))) { CK(!payloads[id]&&!nodes[id]);continue; }
   CK(node&&node==nodes[id]&&node->prev==prev);
   script_command_t *p=(script_command_t*)node->ptr;
   CK(p==payloads[id]&&p->index==(int)id&&p->anim==id+100u&&p->start==(float)id);
   prev=node;node=node->next;
 }
 CK(!node&&commands.get_last()==prev);
 unsigned before=free_payload;
 corrected_cleanup(commands);
 cleanup+=free_payload-before;
 CK(free_payload-before==n-expected_prior);
 CK(!commands.get_count()&&!commands.get_first()&&!commands.get_last()&&event_n==2*n);
 unsigned pos=0;
 for(unsigned phase=0;phase<2;++phase)for(unsigned id=1;id<=n;++id) {
   bool removed=(mask&(1u<<(id-1)))!=0;if(removed!=(phase==0))continue;
   CK(events[pos].kind=='F'&&events[pos].id==id);++pos;
   CK(events[pos].kind=='D'&&events[pos].id==id);++pos;
   CK(!payloads[id]&&!nodes[id]);
 }
 CK(pos==2*n&&!pending_payload&&!pending_node);
 before=free_payload;corrected_cleanup(commands);CK(before==free_payload&&event_n==2*n);
 ++cases;
}
int main() {
 for(unsigned n=0;n<=Max;++n)for(unsigned mask=0;mask<(1u<<n);++mask)one(n,mask);
 CK(cases==8191&&alloc_payload==90114&&free_payload==90114&&alloc_node==90114&&free_node==90114&&prior==45057&&cleanup==45057);
 script_cleanup_receipt[5]=checks;script_cleanup_receipt[6]=cases;
 script_cleanup_receipt[7]=alloc_payload;script_cleanup_receipt[8]=free_payload;
 script_cleanup_receipt[9]=free_node;script_cleanup_receipt[10]=cleanup;script_cleanup_receipt[4]=1;
#ifdef NXDK
 for(;;) Sleep(1000);
#else
 printf("PASS %u checks %u cases %u payload %u node frees %u cleanup\n",checks,cases,free_payload,free_node,cleanup);return 0;
#endif
}
