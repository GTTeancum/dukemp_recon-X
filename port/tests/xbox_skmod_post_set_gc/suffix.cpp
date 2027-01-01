
void anim_set_t::parse(def_obj_t *){CK(false);}
static unsigned phase_first,phase_second,phase_final,verified_refs;
static void expect_delete(unsigned &e,unsigned id) {
    CK(e+3<=event_n);
    CK(events[e].type=='C'&&events[e++].id==id);
    CK(events[e].type=='D'&&events[e++].id==id);
    CK(events[e].type=='F'&&events[e++].id==id);
}
enum { K=4 };
static void verify_list(vptrlist_t &l,const bool *gone,const unsigned *refs) {
    vptrlist_t::node_t *n=l.get_first(),*prev=0;unsigned count=0;
    for(unsigned j=0;j<K;++j)if(!gone[j]){
        CK(n&&n->prev==prev);
        skmod_anim_t *a=(skmod_anim_t*)n->ptr;
        CK(a&&a->anim.context==0x414e494du&&(unsigned)a->anim.id==j+1&&a->refs==(int)refs[j]);
        ++verified_refs;prev=n;n=n->next;++count;
    }
    CK(!n&&l.get_count()==count&&l.get_last()==prev);
}
static void flush_now(vptrlist_t &anims,bool *gone,const unsigned *refs,
                      bool remove_model,unsigned &phase) {
    event_n=0;capture=true;skmod_flush_models();capture=false;
    unsigned e=0;if(remove_model)expect_delete(e,100);
    for(unsigned i=0;i<K;++i)if(!gone[i]&&!refs[i]){
        expect_delete(e,i+1);gone[i]=true;++phase;
    }
    CK(e==event_n&&!errors);verify_list(anims,gone,refs);
}
static void create_set(anim_set_t &s,unsigned mask,skmod_anim_t **a,unsigned *refs) {
    s.loaded=1;s.id_count=1;s.group_count=s.group_capacity=1;
    s.by_id=(anim_group_t*)allocate_array(sizeof(anim_group_t));
    s.groups=(anim_group_t*)allocate_array(sizeof(anim_group_t));
    for(unsigned kind=0;kind<2;++kind) {
        anim_group_t *g=kind?s.groups:s.by_id;
        for(unsigned i=kind;i<K;i+=2)if(mask&(1u<<i)) {
            ++g->count;
            if(i==kind)++g->count; // legitimate duplicate descriptor owners
        }
        g->anims=(anim_desc_t*)allocate_array(g->count*sizeof(anim_desc_t));
        unsigned index=0;
        for(unsigned i=kind;i<K;i+=2)if(mask&(1u<<i)){
            g->anims[index++].anim=a[i];++a[i]->refs;++refs[i];
            if(i==kind){g->anims[index++].anim=a[i];++a[i]->refs;++refs[i];}
        }
        CK(index==g->count);
    }
}
static void one(unsigned pattern,unsigned active){
    bmem_manager bm;vptrlist_t models[256],anims(&bm);ai_server_t ai(&bm);
    CK(!live&&!arrays_live&&!next_id);
    capture=false;event_n=0;
    for(unsigned i=0;i<256;++i){models[i].init_mm(&bm);skmod_models[i]=&models[i];}
    skmod_anims=&anims;
    skmod_model_t *m=new skmod_model_t;
    m->model.context=0x4d4f444cu;m->model.id=100;m->refs=0;m->textures=0;m->texture_count=0;
    next_id=100;models[0].append(m);
    skmod_model_t *retained=new skmod_model_t;
    retained->model.context=0x4d4f444cu;retained->model.id=101;retained->refs=1;retained->textures=0;retained->texture_count=0;
    next_id=101;models[255].append(retained);
    unsigned external=((pattern>>4)^pattern^active)&15u,refs[K]={0};bool gone[K]={false};
    skmod_anim_t *a[K]={0};
    for(unsigned i=0;i<K;++i){
        a[i]=new skmod_anim_t;a[i]->anim.context=0x414e494du;a[i]->anim.id=i+1;
        refs[i]=(external>>i)&1u;a[i]->refs=(int)refs[i];a[i]->hash=(unsigned char)(i+31);
        next_id=i+1;anims.append(a[i]);
    }
    anim_set_t sets[2];unsigned masks[2]={pattern&15u,pattern>>4};
    for(unsigned s=0;s<2;++s){
        create_set(sets[s],masks[s],a,refs);
        if(active&(1u<<s))sets[s].add_ref();
        next_id=110+s;ai.anim_sets.append(&sets[s]);
    }
    flush_now(anims,gone,refs,true,phase_first);
    CK(!models[0].get_count()&&models[255].get_count()==1&&retained->refs==1);
    ai.unload_anim_sets(false);
    for(unsigned s=0;s<2;++s){
        if(active&(1u<<s)) {
            CK(sets[s].loaded==1&&sets[s].refs==1&&sets[s].by_id&&sets[s].groups);continue;
        }
        CK(!sets[s].loaded&&!sets[s].by_id&&!sets[s].groups&&!sets[s].group_count&&!sets[s].id_count&&!sets[s].group_capacity);
        for(unsigned i=0;i<K;++i)if(masks[s]&(1u<<i))refs[i]-=i<2?2u:1u;
    }
    // This is the exact delayed cohort: zero wrappers after unload, before optional second flush.
    verify_list(anims,gone,refs);
    flush_now(anims,gone,refs,false,phase_second);
    CK(models[255].get_count()==1&&retained->refs==1);
    unsigned ignored=0;flush_now(anims,gone,refs,false,ignored);CK(!ignored);
    // Ordinary release of the remaining fixture owners and final cache collection.
    for(unsigned s=0;s<2;++s)if(active&(1u<<s))sets[s].release();
    ai.unload_anim_sets(false);
    for(unsigned s=0;s<2;++s)if(active&(1u<<s)){
        for(unsigned i=0;i<K;++i)if(masks[s]&(1u<<i))refs[i]-=i<2?2u:1u;
    }
    for(unsigned i=0;i<K;++i)if(external&(1u<<i)){
        CK(!gone[i]&&refs[i]==1);CK(skmod_unload_animation(a[i]));--refs[i];
    }
    CK(!arrays_live);flush_now(anims,gone,refs,false,phase_final);
    CK(!anims.get_count());
    --retained->refs;event_n=0;capture=true;skmod_flush_models();capture=false;
    unsigned e=0;expect_delete(e,101);CK(e==event_n);
    while(ai.anim_sets.get_count())ai.anim_sets.remove_pos(ai.anim_sets.get_first());
    CK(!live&&!arrays_live&&!next_id);++cases;
}
int main(){
    for(unsigned m=0;m<256;++m)for(unsigned a=0;a<4;++a)one(m,a);
    CK(cases==1024&&phase_first+phase_second+phase_final==4096&&arrays_allocated==arrays_freed);
    printf("PASS checks=%u cases=%u initial=%u delayed=%u final=%u arrays=%u verified_refs=%u\n",
        checks,cases,phase_first,phase_second,phase_final,arrays_freed,verified_refs);
    return 0;
}
