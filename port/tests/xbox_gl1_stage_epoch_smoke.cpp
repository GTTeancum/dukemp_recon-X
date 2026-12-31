// Synthetic immutable queued-byte ledger; no actual game/asset data.
#include "xbox_gl1_stage_epoch.h"

using A=duke_gl1_epoch_action;
constexpr bool single_cases(){
    duke_gl1_epoch_plan_t p={A::fence,777,888};
    size_t n=999;
    if(duke_gl1_epoch_span(0,n)||n!=999)return false;
    if(duke_gl1_epoch_after_fence(64,80,n)||n!=999)return false;
    if(duke_gl1_plan_epoch(256,128,32,64,p)||p.base!=777||p.next!=888||p.action!=A::fence)return false;
    if(duke_gl1_plan_epoch(0,16,0,16,p)||duke_gl1_plan_epoch(64,80,0,16,p)||
       duke_gl1_plan_epoch(64,64,65,16,p)||duke_gl1_plan_epoch(64,64,0,17,p)||
       duke_gl1_plan_epoch(SIZE_MAX,SIZE_MAX&~size_t(15),0,SIZE_MAX&~size_t(15),p))return false;
    if(!duke_gl1_plan_epoch(0,0,0,80,p)||p.action!=A::grow||p.base||p.next)return false;
    if(!duke_gl1_plan_epoch(4096,80,128,128,p)||p.action!=A::grow)return false;
    if(!duke_gl1_plan_epoch(4096,4096,4032,64,p)||p.action!=A::append||
       p.base!=4032||p.next!=4096)return false;
    if(!duke_gl1_plan_epoch(4096,4096,4096,80,p)||p.action!=A::fence||
       p.base!=0||p.next!=128)return false;
    if(!duke_gl1_plan_epoch(80,80,0,80,p)||p.action!=A::fence||p.next!=80)return false;
    if(!duke_gl1_epoch_after_fence(28672,27232,n)||n!=27264)return false;
    if(!duke_gl1_plan_epoch(28672,27232,n,27232,p)||p.action!=A::fence||
       p.base||p.next!=27264)return false;
    if(!duke_gl1_plan_epoch(28672,27232,n,80,p)||p.action!=A::append||
       p.base!=27264||p.next!=27392)return false;
    return true;
}
template<size_t CAP> constexpr bool immutable_sequence(){
    unsigned char v[CAP]={},expected[CAP]={};
    bool queued[CAP]={};
    size_t cursor=0,watermark=CAP&~size_t(15);
    unsigned appends=0,fences=0;
    for(unsigned i=0;i<48;++i){
        // Independent oracle rounds by counting, not the implementation mask.
        size_t bytes=16u*(1u+((i*7u+3u)%(watermark/16u)));
        size_t padded=bytes;
        while(padded%64u)++padded;
        bool can_append=padded<=CAP-cursor;
        duke_gl1_epoch_plan_t p={};
        if(!duke_gl1_plan_epoch(CAP,watermark,cursor,bytes,p))return false;
        if(can_append){
            if(p.action!=A::append||p.base!=cursor||p.next!=cursor+padded)return false;
            ++appends;
        }else{
            // All queued spans are retained unchanged until modeled actual completion.
            if(p.action!=A::fence||p.base||p.next!=(padded<=CAP?padded:CAP))return false;
            for(size_t j=0;j<CAP;++j){
                if(queued[j]&&v[j]!=expected[j])return false;
                queued[j]=false;
            }
            ++fences;
        }
        if(p.base>CAP||bytes>CAP-p.base||p.next>CAP||p.base%64u)return false;
        for(size_t j=0;j<bytes;++j){
            size_t q=p.base+j;
            if(queued[q])return false;
            v[q]=expected[q]=(unsigned char)(i*31u+j*17u+1u);
            queued[q]=true;
        }
        for(size_t j=0;j<CAP;++j)if(queued[j]&&v[j]!=expected[j])return false;
        cursor=p.next;
    }
    // At least one actual wrap; 80-byte owner also covers padding fallback.
    return fences!=0&&appends+fences==48;
}
static_assert(single_cases(),"epoch arithmetic/invalid/growth");
static_assert(immutable_sequence<64>(),"64-byte owner");
static_assert(immutable_sequence<80>(),"80-byte owner");
static_assert(immutable_sequence<256>(),"256-byte owner");
static_assert(immutable_sequence<512>(),"512-byte owner");
static_assert(immutable_sequence<1008>(),"non-64-multiple owner");
static_assert(immutable_sequence<4096>(),"4096-byte owner");
int main(){
    return !(single_cases()&&immutable_sequence<64>()&&immutable_sequence<80>()&&
             immutable_sequence<256>()&&immutable_sequence<512>()&&
             immutable_sequence<1008>()&&immutable_sequence<4096>());
}
