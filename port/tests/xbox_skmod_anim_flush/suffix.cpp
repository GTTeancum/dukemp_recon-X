
static void expect_delete(unsigned &e,unsigned id){
    CK(e+3<=event_n);
    CK(events[e].type=='C'&&events[e++].id==id);
    CK(events[e].type=='D'&&events[e++].id==id);
    CK(events[e].type=='F'&&events[e++].id==id);
}
template<class T> static void clean(vptrlist_t &l){
    while(l.get_first()){
        vptrlist_t::node_t *n=l.get_first();
        T *x=static_cast<T*>(l.get_ptr(n));delete x;l.remove_pos(n);
    }
    CK(l.get_count()==0&&!l.get_first()&&!l.get_last());
}
static void verify_models(vptrlist_t &l,unsigned first,unsigned kept){
    unsigned count=0;vptrlist_t::node_t *prev=0,*n=l.get_first();
    while(n){
        CK(l.get_prev(n)==prev);
        skmod_model_t *m=static_cast<skmod_model_t*>(l.get_ptr(n));
        CK(count==0&&m->model.context==0x4d4f444cu&&
            (unsigned)m->model.id==first+kept&&m->refs==2&&!m->textures&&m->texture_count==0);
        prev=n;n=l.get_next(n);++count;
    }
    CK(count==1&&l.get_count()==1&&l.get_last()==prev);
}
static void one(unsigned len,unsigned pattern){
    bmem_manager bm;vptrlist_t lists[256],anims(&bm);
    CK(!live&&!next_id);
    capture=false;event_n=0;
    for(unsigned i=0;i<256;++i){lists[i].init_mm(&bm);skmod_models[i]=&lists[i];}
    skmod_anims=&anims;
    for(unsigned bucket=0;bucket<2;++bucket){
        unsigned first=100+bucket*3,kept=bucket?2:0;
        vptrlist_t &l=lists[bucket?255:0];
        for(unsigned k=0;k<3;++k){
            skmod_model_t *m=new skmod_model_t;
            m->model.context=0x4d4f444cu;m->model.id=first+k;
            m->refs=k==kept?2:k==1?0:-1;
            m->textures=0;m->texture_count=0;
            next_id=first+k;l.append(m);
        }
    }
    int refs[6];bool remove[6];bool prefix=true;
    unsigned expected_closed=0,expected_errors=0;
    for(unsigned i=0;i<len;++i){
        refs[i]=(int)(pattern%3)-1;pattern/=3;
        skmod_anim_t *a=new skmod_anim_t;
        a->anim.context=0x414e494du;a->anim.id=i+1;a->refs=refs[i];a->hash=(unsigned char)(31+i);
        next_id=i+1;anims.append(a);
        remove[i]=refs[i]<=0&&(TEST_FIXED||prefix);
        if(refs[i]>0)prefix=false;
        if(remove[i]){++expected_closed;if((i+1)%3==0)++expected_errors;}
        else if(refs[i]<=0)++missed;
    }
    unsigned before_errors=errors;
    capture=true;skmod_flush_models();capture=false;
    unsigned e=0;
    expect_delete(e,101);expect_delete(e,102);expect_delete(e,103);expect_delete(e,104);
    for(unsigned i=0;i<len;++i)if(remove[i])expect_delete(e,i+1);
    CK(e==event_n&&errors-before_errors==expected_errors);
    closed+=expected_closed;
    verify_models(lists[0],100,0);verify_models(lists[255],103,2);
    for(unsigned i=1;i<255;++i)CK(lists[i].get_count()==0&&!lists[i].get_first()&&!lists[i].get_last());
    unsigned count=0;vptrlist_t::node_t *n=anims.get_first(),*prev=0;
    for(unsigned i=0;i<len;++i)if(!remove[i]){
        CK(n&&anims.get_prev(n)==prev);
        skmod_anim_t *a=static_cast<skmod_anim_t*>(anims.get_ptr(n));
        CK(a->anim.context==0x414e494du&&(unsigned)a->anim.id==i+1&&a->refs==refs[i]&&a->hash==31+i);
        prev=n;n=anims.get_next(n);++count;
    }
    CK(!n&&anims.get_count()==count&&anims.get_last()==prev);
    n=anims.get_last();
    for(unsigned i=len;i>0;--i)if(!remove[i-1]){
        CK(n&&static_cast<skmod_anim_t*>(anims.get_ptr(n))->anim.id==(int)i);
        n=anims.get_prev(n);
    }
    CK(!n&&live==count+2);
    clean<skmod_anim_t>(anims);
    clean<skmod_model_t>(lists[0]);clean<skmod_model_t>(lists[255]);
    CK(!live&&!next_id);
    ++cases;
}
int main(){
    unsigned patterns=1;
    for(unsigned len=0;len<=6;++len){
        for(unsigned p=0;p<patterns;++p)one(len,p);
        patterns*=3;
    }
    CK(cases==1093&&(!TEST_FIXED||!missed));
    skmod_fixture_receipt[6]=checks;
    skmod_fixture_receipt[7]=cases;
    skmod_fixture_receipt[8]=closed;
    skmod_fixture_receipt[9]=missed;
    skmod_fixture_receipt[10]=errors;
    skmod_fixture_receipt[5]=1;
    printf("skmod fixture PASS fixed=%u checks=%u cases=%u anim_closes=%u missed=%u mock_errors=%u\n",
        TEST_FIXED,checks,cases,closed,missed,errors);
#ifdef NXDK
    for(;;)Sleep(1000);
#endif
    return 0;
}
