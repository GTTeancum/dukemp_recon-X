#include <assert.h>
#include <stdint.h>
#include <stdio.h>
struct decoded_t {void*data;int room;int64_t start,count;};
struct port_sound_t {int frames,channels;const void*file;int voices;decoded_t all;port_sound_t*next;};
static port_sound_t*sounds;static int kept;
static uint32_t split_checked(uint64_t n,uint32_t&overflow){if(n>UINT32_MAX){++overflow;return UINT32_MAX;}return (uint32_t)n;}
static uint64_t split_bytes(int f,int c,uint32_t&invalid){if(f<0||c<1||c>2){++invalid;return 0;}return (uint64_t)(unsigned)f*(unsigned)c*2;}
#include "xbox_audio_decode_depth.inc"
int main(){
 static char dummy;
 port_sound_t a={32768,2,&dummy,2,{&dummy,32768,0,16384},nullptr};
 port_sound_t b={65536,1,&dummy,0,{&dummy,65536,0,0},nullptr};
 port_sound_t c={32768,1,nullptr,1,{&dummy,32768,0,32768},nullptr};
 port_sound_t d={8,2,&dummy,1,{&dummy,8,0,8},nullptr};
 a.next=&b;b.next=&c;c.next=&d;sounds=&a;kept=327712;
 auto&r=duke_xbox_audio_decode_depth_receipt;observe_audio_decode_depth(true);
 assert(r.valid&&r.logical==327712&&r.decoded_only==65536&&r.encoded_full==262176&&r.encoded_prefix==65568);
 assert(r.encoded_count==3&&r.partial_count==2&&r.referenced_count==2&&r.partial_referenced==1);
 assert(r.referenced_full==131104&&r.referenced_prefix==65568);
 assert(r.vm_candidate_count==2&&r.vm_full_pages==64&&r.vm_prefix_pages_with_metadata==18&&r.vm_potential_pages==46&&r.largest_potential_pages==31);
 observe_audio_decode_depth(false);assert(r.sequence==2);
 a.all.count=32768;observe_audio_decode_depth(false);assert(r.sequence==4&&r.valid&&r.vm_candidate_count==1&&r.vm_potential_pages==31);
 b.all.count=65536;observe_audio_decode_depth(false);assert(r.sequence==6&&r.valid&&r.vm_candidate_count==0&&r.encoded_prefix==262176);
 b.all.count=65537;observe_audio_decode_depth(false);assert(r.sequence==8&&!r.valid&&r.invalid);
 puts("PASS exact shared decode prefix, owner accounting, page arithmetic, full progression, invalid bounds");
}
