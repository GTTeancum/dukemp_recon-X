// Optional metadata-only census of exact live compressed owners.
// Never changes the selected codec, source bytes, GL state or allocations.
extern "C" uint32_t duke_pbgl_owner_storage(unsigned id,uint32_t out[6]);
struct dxt_opacity_receipt_t {
    uint32_t magic[4],version,size,sequence,status,events,samples,invalid,note_invalid,
        live_bc1,live_bc3,complete_bc3,known_bc3,opaque_bc3,
        bc3_payload,bc3_physical,opaque_payload,opaque_physical,
        bc1_estimate_payload,bc1_estimate_pages,saving_pages,largest_saving,
        small_bc1,small_bc3,small_payload,small_physical,small_classes[4],small_ideal_pages,
        free_pages,observed_levels,opaque_levels,nonopaque_levels,unknown_levels;
};
static_assert(sizeof(dxt_opacity_receipt_t)==156,"DXT opacity receipt");
extern "C" {alignas(16) volatile dxt_opacity_receipt_t duke_xbox_dxt_opacity_receipt={
    {0x454b5544,0x5141504f,0x314c4758,0x54504352},1,sizeof(dxt_opacity_receipt_t)
};}
uint32_t opacity_sequence,opacity_events,opacity_samples,opacity_note_invalid,
    opacity_observed,opacity_opaque,opacity_nonopaque,opacity_unknown;
static void opacity_sample(){
    dxt_opacity_receipt_t a={};
    a.status=1;a.events=opacity_events;a.samples=++opacity_samples;a.note_invalid=opacity_note_invalid;
    a.observed_levels=opacity_observed;a.opaque_levels=opacity_opaque;
    a.nonopaque_levels=opacity_nonopaque;a.unknown_levels=opacity_unknown;
    a.free_pages=port_xbox_gl1_free_pages();
    unsigned walked=0;
    for(const texture_t*t=textures;t;t=t->next){
        if(++walked>4096u){++a.invalid;break;}
        if(!t->internal||!t->dxt_mode)continue;
        auto mode=(port_xbox_dxt_mode)t->dxt_mode;
        if((mode!=PORT_XBOX_DXT1&&mode!=PORT_XBOX_DXT5)||
            (mode==PORT_XBOX_DXT1&&t->internal!=GL_RGB8)||
            (mode==PORT_XBOX_DXT5&&t->internal!=GL_RGBA8)){++a.invalid;continue;}
        size_t plain=0,bytes=0;
        uint32_t q[6]={};
        if(!port_xbox_dxt_chain_budget((unsigned)t->base_width,(unsigned)t->base_height,t->dxt_levels,mode,plain,bytes)||
           !bytes||bytes>64u*1024u*1024u||!duke_pbgl_owner_storage(t->name,q)||
           q[0]!=1u||q[1]||q[3]!=bytes||q[4]!=1u||q[5]!=q[2]||
           q[2]!=((bytes+4095u)&~(size_t)4095u)){++a.invalid;continue;}
        if(mode==PORT_XBOX_DXT1)++a.live_bc1;
        else {
            ++a.live_bc3;a.bc3_payload+=q[3];a.bc3_physical+=q[2];
            uint16_t mask=port_dxt_level_mask(t->dxt_levels);
            if(t->opacity.known&port_dxt_opacity_complete){
                ++a.complete_bc3;
                if((t->opacity.known&mask)==mask)++a.known_bc3;
            }
            if(port_dxt_opacity_all(t->opacity,t->dxt_levels)){
                ++a.opaque_bc3;a.opaque_payload+=q[3];a.opaque_physical+=q[2];
                // Identical extents/block layout, BC1 uses half BC3 bytes.
                uint32_t smaller=q[3]/2u,pages=(smaller+4095u)/4096u;
                uint32_t saved=q[2]/4096u-pages;
                a.bc1_estimate_payload+=smaller;a.bc1_estimate_pages+=pages;
                a.saving_pages+=saved;if(saved>a.largest_saving)a.largest_saving=saved;
            }
        }
        if(q[3]<=2048u){
            if(mode==PORT_XBOX_DXT1)++a.small_bc1;else ++a.small_bc3;
            a.small_payload+=q[3];a.small_physical+=q[2];
            unsigned cls=0;while((256u<<cls)<q[3])++cls;
            if(cls>=4u){++a.invalid;continue;}++a.small_classes[cls];
        }
    }
    for(unsigned i=0;i<4;++i){unsigned slots=16u>>i;a.small_ideal_pages+=(a.small_classes[i]+slots-1u)/slots;}
    if(a.invalid)a.status=2;
    volatile auto&r=duke_xbox_dxt_opacity_receipt;
    __atomic_store_n(&r.sequence,++opacity_sequence,__ATOMIC_SEQ_CST);
    // Preserve initialized receipt identity and sequence.
    const unsigned char *src=(const unsigned char*)&a.status;
    volatile unsigned char *dst=(volatile unsigned char*)&r.status;
    for(size_t i=0;i<sizeof(a)-7u*sizeof(uint32_t);++i)dst[i]=src[i];
    __atomic_store_n(&r.sequence,++opacity_sequence,__ATOMIC_RELEASE);
}
static void opacity_event(bool force){
    ++opacity_events;
    if(force||opacity_events==1u||!(opacity_events&7u))opacity_sample();
}
static void opacity_invalidate(){
    volatile auto&r=duke_xbox_dxt_opacity_receipt;
    __atomic_store_n(&r.sequence,++opacity_sequence,__ATOMIC_SEQ_CST);
    r.status=0;
    __atomic_store_n(&r.sequence,++opacity_sequence,__ATOMIC_RELEASE);
}
static bool opacity_note(texture_t&t,unsigned level,const pixel_plan_t&p,const void*data,bool whole){
    uint32_t q[6]={};
    unsigned cls=port_dxt_alpha_class((const unsigned char*)data,p.n,p.components);
    ++opacity_observed;
    if(cls==2u)++opacity_opaque;else if(cls==1u)++opacity_nonopaque;else ++opacity_unknown;
    if(!duke_pbgl_dxt_info(level,q)||q[0]!=DUKE_PBGL_DXT5||
       !port_dxt_opacity_update(t.opacity,level,t.dxt_levels,q[4],whole,cls)){
        t.opacity={};++opacity_note_invalid;return false;
    }
    return true;
}
