static void worker_drop(port_sound_t*s){
    const uint32_t ticket=psr_drop_ticket(s);
    // Modeled original owner release. No actual decoder/audio, this fixture
    // only tests publication order and genuine action eligibility.
    ck(s->given_back&&!s->voices&&!s->retired);ev(6);s->retired=true;
    psr_drop_complete(ticket,true);
}
static void worker_take_one(){
    ck(taken.v<written.v);auto q=queue[taken.v++%ORDERS];
    psr_take_forget(q.s,q.ticket);q.s->given_back=true;
    if(!q.s->voices)worker_drop(q.s);
}
static void worker_last_voice(port_sound_t*s){ck(s->voices==1&&s->given_back);--s->voices;worker_drop(s);}

static port_sound_t *load_one(c_item_t&i,unsigned bytes,bool wav=false,unsigned voices=0){
 source_bytes=bytes;source_wav=wav;source_voices=voices;unsigned before=nev;
 auto*p=(sound_item_t*)d.ci_mem_load(&i);ck(p&&nev==before+3&&events[before]==1&&events[before+1]==2&&events[before+2]==3);return p->sound;
}
static void step(){ssc_pressure_step();}
int main(){
 memory_manager m={};c_item_t slab[256]={};c_item_t*tab[]={slab};m.citems=tab;m.num_citas=1;m.ticker=777;
 for(unsigned i=0;i<256;++i){slab[i].manager=&m;slab[i].index=i;slab[i].atime=1;slab[i].name_hash=i+111;}
 port_sound_t *owners[9];for(unsigned i=0;i<9;++i){slab[i].flags=CI_USED;slab[i].ci_ops=&ops;owners[i]=load_one(slab[i],(i+1)*65536u,i==3,i==1?1u:0u);}
 slab[0].refs=1;slab[2].fixed=1;slab[5].atime=777;slab[6].locked=1;slab[7].hw_refs=1;slab[8].parent=slab;
 port_xbox_source_sound_cache_t q={};ck(!ssc_scan(q)&&q.eligible_items==3&&q.eligible_bytes==7u*65536u);
 pages=512;step();ck(!sp_requests&&!sp_pending);
 pages=511;unsigned e=nev;step();ck(sp_requests==1&&sp_pending==1&&sp_acks==0&&sp_bytes==131072u&&sp_selected==131072u&&sp_acked==0);
 ck(nev==e+2&&events[e]==4&&events[e+1]==5&&slab[1].flags==CI_USED&&!slab[1].mem_data&&!owners[1]->given_back&&!owners[1]->retired);
 ck(slab[4].flags==0x49&&m.mem_lru.last==&slab[0]&&slab[0].m_lru.prev==&slab[2]);
 step();ck(sp_requests==1&&sp_pending==1);
 worker_take_one();ck(owners[1]->given_back&&!owners[1]->retired&&port_xbox_sound_pressure_state(1)==2);
 step();ck(sp_pending==1&&sp_acks==0);
 worker_last_voice(owners[1]);ck(port_xbox_sound_pressure_state(1)==3&&owners[1]->retired);
 step();ck(!sp_pending&&sp_acks==1&&sp_acked==131072u&&sp_after==511u);
 step();ck(sp_requests==2&&sp_pending==2&&sp_bytes==327680u&&slab[3].flags==0x49&&slab[4].flags==CI_USED);
 worker_take_one();ck(owners[4]->retired&&port_xbox_sound_pressure_state(2)==3);step();
 ck(sp_acks==2&&sp_selected==458752u&&sp_acked==458752u&&!sp_pending&&!sp_disabled);
 pages=768;step();ck(!sp_active&&sp_requests==2);
 auto*reload=load_one(slab[1],131072u);ck(reload!=owners[1]&&!reload->given_back&&!reload->retired&&slab[1].flags==0x49);
 // Original ordinary non-pressure source free retains number=0 and does
 // not change the tagged acknowledgment. Cleanup all remaining owners.
 for(unsigned i=0;i<9;++i)if(slab[i].mem_data){d.ci_mem_free(&slab[i]);worker_take_one();}
 ck(!ssc_tracked&&!ssc_manager&&written.v==taken.v&&SDL_GetAtomicInt(&psr_done)==2&&sp_requests==2&&sp_acks==2);
 ck(!sp_disabled&&!SDL_GetAtomicInt(&psr_bad)&&!psr_worker_owner&&!psr_armed);
 printf("PASS source-pressure %u checks; exact source callbacks + single-ticket modeled worker lifecycle\n",checks);
}
