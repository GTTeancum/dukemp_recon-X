static uint32_t created,retired,got,current,peak_count,current_use,peak_use,allocated_use,freed_use;
static uint32_t ge,gl,go,gli,goi,gml,gmo,re,rl,ro;
static void inspect(){
 volatile def_child_pool_receipt_t&r=duke_def_child_pool_receipt;
 ck(r.version==1&&r.size==124&&r.events==created+retired+got&&r.sequence==2*r.events&&!r.invalid&&!def_child_pool_busy);
 ck(r.status==(r.events?1u:0u)&&r.owner_thread==(r.events?28u:0u));
 ck(r.created==created&&r.retired==retired&&r.gets==got&&r.live_count==current&&r.peak_count==peak_count);
 ck(r.live_usable==current_use&&r.peak_usable==peak_use&&r.allocated_usable==allocated_use&&r.freed_usable==freed_use);
 ck(r.get_empty==ge&&r.get_nonempty_list==gl&&r.get_nonempty_owned==go&&r.get_list_items==gli&&r.get_owned_items==goi);
 ck(r.max_get_list==gml&&r.max_get_owned==gmo&&r.retire_empty==re&&r.retire_nonempty_list==rl&&r.retire_nonempty_owned==ro);
 if(r.events)ck(r.pool_size==sizeof(def_pool_t));
}
static void get(def_obj_t*p,unsigned l,unsigned o){
 ck(p->children->get_count()==(int)l&&p->children->count==(int)o);
 def_pool_t*before=p->children;const unsigned before_live=live;
 ck(p->get_children()==before&&live==before_live);
 ++got;if(!l&&!o)++ge;if(l)++gl;if(o)++go;gli+=l;goi+=o;
 if(gml<l)gml=l;if(gmo<o)gmo=o;inspect();
}
int main(){
 inspect();
 for(unsigned r=0;r<128;++r){
  def_obj_t *p[16]={};bmem_manager b,e;
  for(unsigned j=0;j<16;++j){
   const unsigned before=live;p[j]=new def_obj_t(&b,&e);
   ck(live==before+2&&p[j]->children->parent==p[j]&&!p[j]->children->count&&!p[j]->children->list);
   unsigned u=malloc_usable_size(p[j]->children);ck(u>=sizeof(def_pool_t));
   ++created;++current;current_use+=u;allocated_use+=u;
   if(peak_count<current)peak_count=current;if(peak_use<current_use)peak_use=current_use;
   inspect();get(p[j],0,0);
  }
  for(unsigned j=0;j<16;++j){
   unsigned l=(r+j*3)%13,o=(r+j*7)%11;
   p[j]->children->list=l;p[j]->children->count=o;get(p[j],l,o);
   if(j%3==0){p[j]->clear();get(p[j],0,0);}
  }
  for(unsigned j=16;j>0;--j){
   def_pool_t*c=p[j-1]->children;unsigned l=c->list,o=c->count,u=malloc_usable_size(c);
   const unsigned before=live;delete p[j-1];ck(live+2==before);
   ++retired;--current;current_use-=u;freed_use+=u;
   if(!l&&!o)++re;if(l)++rl;if(o)++ro;
   inspect();
  }
  ck(!live&&allocs==frees&&!current&&!current_use);
 }
 ck(created==2048&&retired==created&&got==4864&&allocated_use==freed_use);
 printf("PASS %u checks %u created/retired %u gets actual alloc/free %u/%u\n",checks,created,got,allocs,frees);
 printf("get empty%u list%u owned%u items%u/%u max%u/%u retire empty%u list%u owned%u pool%u peak%u/%u\n",ge,gl,go,gli,goi,gml,gmo,re,rl,ro,(unsigned)sizeof(def_pool_t),peak_count,peak_use);
}
