static bool ck(bool ok,const char *label){
    ++checks;if(ok)return true;printf("HOLD case=%lu check=%lu %s\n",cases,checks,label);return false;
}
static bool compare(bool expect_hit,bool clear_flags) {
    ++cases;
    if(clear_flags && feclearexcept(FE_ALL_EXCEPT))return false;
    fenv_t env;if(fegetenv(&env))return false;
    const fp_observation pre=fp_now();
    matrix_t base,out;memset(&base,0xA5,sizeof(base));memset(&out,0x5A,sizeof(out));
    unsigned long w0=workspace_calls,b0=baseline_tans,c0=candidate_tans;
    errno=123;baseline_projection(&base);int base_errno=errno;const fp_observation after_base=fp_now();
    if(fesetenv(&env))return false;
    errno=123;candidate_projection(&out);int cand_errno=errno;const fp_observation after_cand=fp_now();
    if(!ck(workspace_calls==w0+2&&baseline_tans==b0+1,"calls"))return false;
#if DUKEMP_XBOX_PROJECTION_CACHE
    if(!ck(candidate_tans==c0+(expect_hit?0:1),"hit/miss"))return false;
#else
    (void)expect_hit;if(!ck(candidate_tans==c0+1,"OFF always calculate"))return false;
#endif
    if(candidate_tans==c0)++hits;else ++misses;
    for(unsigned i=0;i<16;++i){
        if(bits(base.data[i])!=bits(out.data[i])){printf("matrix[%u] %08x %08x\n",i,bits(base.data[i]),bits(out.data[i]));return ck(false,"bits");}
        if(!ck(true,"bits"))return false;
    }
    if(!ck(base_errno==cand_errno,"errno"))return false;
    if(!ck((after_base.sw&0x3f)==(after_cand.sw&0x3f) && (after_base.mx&0x3f)==(after_cand.mx&0x3f),"sticky flags"))return false;
    if(!ck(after_base.cw==pre.cw&&after_cand.cw==pre.cw&&(after_base.mx&~0x3fu)==(pre.mx&~0x3fu)&&(after_cand.mx&~0x3fu)==(pre.mx&~0x3fu),"control"))return false;
    if(!ck((after_base.sw&0x3800)==(pre.sw&0x3800)&&(after_cand.sw&0x3800)==(pre.sw&0x3800),"x87 stack top"))return false;
    return true;
}
static bool repeated(bool ordinary){
    if(!compare(false,true))return false;
    for(unsigned j=0;j<5;++j)if(!compare(ordinary,false))return false;
    return true;
}
int main(){
    if(fesetround(FE_TONEAREST))return 1;
    // Every row has a distinct projection key. Actual nested UI workspace
    // transformation is the extracted original true-wide source function.
    for(unsigned r=0;r<24;++r)for(unsigned i=0;i<128;++i){
        depth=(r%3==2)?2:1;xedge=(r%3)?(4.0f/3.0f):1.0f;yedge=1.0f;
        float width=(r%3)?1280.0f:640.0f,height=(r%3)?720.0f:480.0f;
        if(r%4==3){width=480.0f;height=640.0f;}
        float left=(float)(int(i%9)-4)*3.25f,bottom=(float)(int(i%11)-5)*2.5f;
        workspace.l=left;workspace.r=left+width;workspace.b=bottom;workspace.t=bottom+height;
        root_projection.z_near=1.0f+(float)(i%12)/4.0f;
        root_projection.z_far=1000.0f+(float)(r*128+i)*8.0f;
        root_projection.fov=30.0f+(float)(i%100);
        if(!repeated(true))return 1;
    }
    // Ordinary same aspect, but actual different raw extents; signed-zero
    // origins and projection mutation exercise key recomputation.
    depth=1;xedge=yedge=1.0f;workspace.l=fb(0x80000000u);workspace.b=0.0f;
    workspace.r=1024.0f;workspace.t=768.0f;
    root_projection.z_near=4;root_projection.z_far=8000;root_projection.fov=90;
    if(!repeated(true))return 1;
    workspace.l=0.0f;workspace.b=fb(0x80000000u);
    if(!compare(true,false))return 1;
    // Clear sticky flags to force the original math if it previously set one.
    // A fill that was truly exact may already have none; use observed status.
#if DUKEMP_XBOX_PROJECTION_CACHE
    bool require_flags=projection_cache.sw_required||projection_cache.mx_required;
    if(!compare(!require_flags,true))return 1;
#else
    if(!compare(false,true))return 1;
#endif
    // Out-of-cache ordinary finite extremes and pure numeric FP fallback.
    // No asset or guest input. NaNs are quiet; no invalid memory access.
    const uint32_t fovs[]={0x00000000u,0x80000000u,0x3f000000u,0x43340000u,0x7fc12345u,0x7f800000u,0xff800000u};
    for(unsigned j=0;j<sizeof(fovs)/sizeof(fovs[0]);++j){
        root_projection.fov=fb(fovs[j]);if(!repeated(false))return 1;
    }
    root_projection.fov=90;root_projection.z_near=fb(0x80000000u);if(!repeated(false))return 1;
    root_projection.z_near=4;root_projection.z_far=4;if(!repeated(false))return 1;
    root_projection.z_far=8000;workspace.r=0.0f;workspace.t=0.0f;if(!repeated(false))return 1;
    workspace.r=fb(0x7fc12345u);workspace.t=720;if(!repeated(false))return 1;
    workspace.r=20000;workspace.t=12000;if(!repeated(false))return 1;
    workspace.r=1280;workspace.t=720;root_projection.z_near=4;root_projection.z_far=9000;root_projection.fov=95;
    const int modes[]={FE_DOWNWARD,FE_UPWARD,FE_TOWARDZERO};
    for(unsigned j=0;j<3;++j){if(fesetround(modes[j])||!repeated(false))return 1;}
    if(fesetround(FE_TONEAREST)||!repeated(true))return 1;
    printf("PASS checks=%lu cases=%lu hits=%lu misses=%lu workspace=%lu baseline_tans=%lu candidate_tans=%lu\n",checks,cases,hits,misses,workspace_calls,baseline_tans,candidate_tans);
    return 0;
}
