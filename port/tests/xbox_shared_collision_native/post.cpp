
static void verify(cdata_t *p) {
    static const float normals[6][4]={{0,1,0,0},{0,-1,0,0},{1,0,0,0},
        {-1,0,0,0},{0,0,1,0},{0,0,-1,0}};
    check(p!=NULL); check(!p->next); check(p->count==6); check(p->material_idx==0);
    // Compare only the six valid planes of the typed owner.
    for(unsigned i=0;i<6;i++) for(unsigned j=0;j<4;j++)
        check(p->planes[i][j]==normals[i][j]);
}
static void pair_query(cdata_t *p,cdata_t *q,unsigned n){
    vec3_t box((float)(n+1),(float)(2*n+2),(float)(4*n+4));
    vec3_t in(0,0,0);
    for(unsigned k=0;k<3;k++) for(int sign=-1;sign<=1;sign+=2){
        vec3_t out(0,0,0); out[k]=2.0f*sign*box[k];
        vec3_t boundary(0,0,0); boundary[k]=(float)sign*box[k];
        check(cdata_clip_point(p,in,box));
        check(cdata_clip_point(q,in,box));
        check(!cdata_clip_point(p,out,box));
        check(!cdata_clip_point(q,out,box));
        check(cdata_clip_point(p,boundary,box));
        check(cdata_clip_point(q,boundary,box));
        vec3_t h0(13,17,19),h1=h0;
        vec4_t r0(23,29,31,37),r1=r0;
        check(cdata_clip_vector(p,out,in,box,&h0,&r0));
        check(cdata_clip_vector(q,out,in,box,&h1,&r1));
        check(!memcmp(h0.dp(),h1.dp(),12));
        check(!memcmp(r0.dp(),r1.dp(),16));
        for(unsigned j=0;j<3;j++){
            check(h0[j]==boundary[j]); check(r0[j]==(j==k?(float)sign:0.0f));
        }
        check(r0[3]==0.0f);
        // Entirely outside same plane: original leaves output untouched.
        vec3_t far=out; far[k]*=2.0f; h0.set(13,17,19); h1=h0;
        r0.set(23,29,31,37);r1=r0;
        check(!cdata_clip_vector(p,out,far,box,&h0,&r0));
        check(!cdata_clip_vector(q,out,far,box,&h1,&r1));
        check(!memcmp(h0.dp(),h1.dp(),12)); check(!memcmp(r0.dp(),r1.dp(),16));
        check(h0[0]==13 && h0[1]==17 && h0[2]==19);
        check(r0[0]==23 && r0[1]==29 && r0[2]==31 && r0[3]==37);
    }
}
extern "C" volatile uint32_t collision_fixture_receipt[12];
volatile uint32_t collision_fixture_receipt[12]={0x43424f58u,1,48,0};
extern "C" int main(){
    check(sizeof(cdata_t)==8 && sizeof(vec4_t)==16);
    cdata_t *const expected=xbox_default_collision_data();
    // Must be initialized by the actual CRT/module constructor before entry.
    verify(expected);
    for(unsigned n=0;n<128;n++){
        baseline_owner b; shared_owner a;
        b.build_collision_data(); a.build_collision_data();
        check(a.collision_data==expected && b.collision_data!=expected);
        {
            baseline_owner b2; shared_owner a2;
            b2.build_collision_data(); a2.build_collision_data();
            check(a2.collision_data==expected && b2.collision_data!=b.collision_data);
            for(unsigned k=0;k<4;k++){
                b.build_collision_data(); b2.build_collision_data();
                a.build_collision_data(); a2.build_collision_data();
                check(a.collision_data==expected && a2.collision_data==expected);
                check(b.collision_data!=b2.collision_data);
                verify(b.collision_data); verify(a.collision_data);
                pair_query(b.collision_data,a.collision_data,n);
                pair_query(b2.collision_data,a2.collision_data,n);
            }
        }
        check(live==104);verify(a.collision_data);pair_query(b.collision_data,a.collision_data,n);
    }
    check(live==0 && allocs==1280 && frees==allocs && peak==208);
    collision_fixture_receipt[4]=checks;
    collision_fixture_receipt[5]=allocs;
    collision_fixture_receipt[6]=frees;
    collision_fixture_receipt[7]=live;
    collision_fixture_receipt[8]=peak;
    collision_fixture_receipt[9]=128;
    collision_fixture_receipt[10]=sizeof(cdata_t);
    collision_fixture_receipt[11]=sizeof(xbox_default_collision_box_t);
    collision_fixture_receipt[3]=1; // publish terminal only after all real checks
    return 0;
}
