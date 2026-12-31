#include <stdint.h>
#include <stdio.h>
#include <assert.h>
struct decoded_t{void*data;int room;};
struct port_sound_t{port_sound_t*next;int frames,channels,voices,size;const void*file;decoded_t all;};
struct port_voice_t{port_voice_t*next;port_sound_t*sound;decoded_t own,*from;bool playing;unsigned char source_request_kind;};
static port_voice_t*voices;static port_sound_t*sounds;static int kept;
enum {AHEAD=16384,LONG_STREAM=4<<20};
static uint32_t split_checked(uint64_t n,uint32_t &overflow){if(n>UINT32_MAX){++overflow;return UINT32_MAX;}return (uint32_t)n;}
static uint64_t split_bytes(int frames,int channels,uint32_t &invalid){if(frames<0||channels<1||channels>2){++invalid;return 0;}return (uint64_t)(unsigned)frames*(unsigned)channels*2;}
#include "xbox_audio_stream_sources.inc"
static port_sound_t s[6];static port_voice_t v[7];static short token;static char file;
static void sound(unsigned i,unsigned n,int channels,int refs,bool encoded,bool decoded){
 s[i].next=i==5?nullptr:s+i+1;s[i].frames=(int)(n/(channels*2));s[i].channels=channels;s[i].voices=refs;
 s[i].size=encoded?(int)(100+i):0;s[i].file=encoded?&file:nullptr;
 s[i].all={decoded?(void*)&token:nullptr,s[i].frames};if(decoded)kept+=(int)n;
}
static void voice(unsigned i,unsigned si,unsigned kind,bool ring){
 v[i].next=i==6?nullptr:v+i+1;v[i].sound=s+si;v[i].source_request_kind=(unsigned char)kind;v[i].playing=true;
 v[i].from=ring?&v[i].own:&s[si].all;if(ring)v[i].own={&token,AHEAD*2};
 stream_source_accept(v+i);
}
int main(){
 sound(0,524288,2,0,true,true);sound(1,262144,2,2,true,true);
 sound(2,1572864,2,1,true,true);sound(3,524288,2,2,true,true);
 sound(4,786432,1,1,true,false);sound(5,131072,1,1,false,true);
 voice(0,1,1,false);voice(1,1,1,false);voice(2,2,3,false);
 voice(3,3,1,false);voice(4,3,3,false);voice(5,4,2,true);voice(6,5,3,false);
 voices=v;sounds=s;auto&r=duke_xbox_audio_stream_sources_receipt;
 observe_audio_stream_sources(true);
 assert(r.valid&&r.sequence==2&&r.snapshots==1&&r.invalid==0&&r.overflow==0);
 assert(r.accepted[0]==3&&r.accepted[1]==1&&r.accepted[2]==3);
 assert(r.live[0]==3&&r.live[1]==1&&r.live[2]==3);
 assert(r.shared[0]==3&&r.shared[1]==0&&r.shared[2]==3&&r.rings[1]==1&&r.ring_bytes[1]==65536);
 assert(r.owner_count[0]==1&&r.owner_count[1]==1&&r.owner_count[2]==1&&r.owner_count[3]==2&&r.owner_count[4]==1);
 assert(r.decoded_bytes[0]==524288&&r.decoded_bytes[1]==262144&&r.decoded_bytes[2]==0&&r.decoded_bytes[3]==1703936&&r.decoded_bytes[4]==524288);
 assert(r.encoded_bytes[0]==100&&r.encoded_bytes[1]==101&&r.encoded_bytes[2]==104&&r.encoded_bytes[3]==102&&r.encoded_bytes[4]==103);
 assert(r.candidate_count==1&&r.candidate_decoded==1572864&&r.candidate_ring==131072&&r.candidate_max==1572864);
 for(unsigned i=0;i<3;++i)assert(r.threshold_count[i]==1&&r.threshold_saving[i]==1441792);
 observe_audio_stream_sources(false);assert(r.sequence==2);
 voices=v+1;--s[1].voices;stream_source_retire();observe_audio_stream_sources(false);
 assert(r.sequence==4&&r.valid&&r.live[0]==2&&r.accepted[0]==3&&r.owner_count[1]==1&&r.decoded_bytes[1]==262144);
 v[1].source_request_kind=0;stream_source_retire();observe_audio_stream_sources(false);assert(r.sequence==6&&!r.valid&&r.invalid);
 puts("PASS source request aggregation, unique owners, three threshold savings, unchanged epoch, drop, invalid tag");return 0;
}
