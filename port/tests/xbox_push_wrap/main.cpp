#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <pbkit/pbkit.h>
#include <pbgl.h>
#include <GL/gl.h>
#include "xbox_system.h"
#include "xbox_pbgl_display.h"
extern "C" int duke_pbkit_color_request(unsigned),duke_pbgl_context_retained(void);
extern "C" uint32_t duke_pbkit_push_allocation_bytes(void),duke_pbkit_color_allocation_bytes(void),duke_pbkit_depth_allocation_bytes(void),duke_pbkit_dual_state(unsigned);
struct wrap_t{uint32_t magic[4],version,size,seq,status,epoch,nominal,blocks,bytes_lo,bytes_hi,attempts,old_matches,head_matches,failures,max_block,peak_end,last_old_offset,last_old_get_offset,last_head_get_offset,open,hold;};
static_assert(sizeof(wrap_t)==96,"wrap ABI");
extern "C" volatile wrap_t duke_pbkit_wrap_note;
extern "C" void duke_pbkit_wrap_snapshot(void);
struct draw_t{uint32_t bytes,blocks,wraps,olds,heads,peak,maxblock,markers,backgrounds;};
struct row_t{uint32_t nominal,before,opened,backing,color,depth,closed,presents,close_vbl,close_dma;draw_t draw[2];};
struct fixture_t{uint32_t magic[4],version,size,seq,status,checks,hold,cycles;row_t row[4];};
extern "C" {alignas(16) volatile fixture_t duke_push_wrap_fixture={{0x454b5544,0x50415257,0x324b4250,0x54504352},1,sizeof(fixture_t),0,0,0,0,0,{}};}
static auto&r=duke_push_wrap_fixture;
static bool ck(bool v){++r.checks;if(!v){r.hold=r.checks;return false;}return true;}
static bool snap(wrap_t&n){duke_pbkit_wrap_snapshot();auto&s=duke_pbkit_wrap_note;uint32_t a=__atomic_load_n(&s.seq,__ATOMIC_ACQUIRE);auto*p=(const volatile unsigned char*)&s;auto*q=(unsigned char*)&n;for(unsigned i=0;i<sizeof(n);++i)q[i]=p[i];return a&&!(a&1)&&a==n.seq&&a==__atomic_load_n(&s.seq,__ATOMIC_ACQUIRE)&&n.magic[0]==0x454b5544&&n.magic[1]==0x50415257&&n.magic[2]==0x314b4250&&n.magic[3]==0x54504352&&n.version==1&&n.size==sizeof(n)&&n.status==1&&!n.hold&&!n.open&&!n.failures&&n.attempts==n.old_matches&&n.attempts==n.head_matches&&n.max_block<=8192&&n.peak_end<=n.nominal;}
static uint64_t bytes(const wrap_t&n){return ((uint64_t)n.bytes_hi<<32)|n.bytes_lo;}
enum{B=375};struct vertex{float x,y,z;};static GLushort i16[B*240];static GLuint i32[B*120];
static int mx(unsigned b){return 20+(int)(b%20)*30;}static int my(unsigned b){return 14+(int)(b/20)*24;}
static void fill(vertex*v){for(unsigned b=0;b<B;++b){float x=(float)mx(b),y=(float)my(b);v[3*b]={x-7,y-7,0};v[3*b+1]={x+7,y-7,0};v[3*b+2]={x,y+7,0};for(unsigned j=0;j<240;++j)i16[b*240+j]=(GLushort)(3*b);for(unsigned j=0;j<120;++j)i32[b*120+j]=3*b;for(unsigned j=0;j<3;++j){i16[b*240+(b&1?237:0)+j]=(GLushort)(3*b+j);i32[b*120+(b&1?117:0)+j]=3*b+j;}}}
static bool pixel(int x,int y,uint32_t rgb){unsigned char p[4]={};glReadPixels(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,p);return glGetError()==GL_NO_ERROR&&((uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16)==rgb;}
static bool cycle(unsigned row,unsigned nominal){auto&c=r.row[row];c.nominal=nominal;c.before=port_xbox_gl1_free_pages();if(!ck(c.before&&!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&duke_pbkit_color_request(2)))return false;pb_size(nominal);if(!ck(port_xbox_gl1_open(640,480)))return false;c.opened=port_xbox_gl1_free_pages();c.backing=duke_pbkit_push_allocation_bytes();c.color=duke_pbkit_color_allocation_bytes();c.depth=duke_pbkit_depth_allocation_bytes();if(!ck(c.backing==nominal+8192&&c.color==2457600u&&c.depth==1228800u))return false;
 vertex*v=(vertex*)pbgl_alloc(sizeof(vertex)*3*B);if(!ck(v))return false;fill(v);glViewport(0,0,640,480);glMatrixMode(GL_PROJECTION);glLoadIdentity();glOrtho(0,640,480,0,-1,1);glMatrixMode(GL_MODELVIEW);glLoadIdentity();glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_TEXTURE_2D);glColor4ub(255,255,255,255);glEnableClientState(GL_VERTEX_ARRAY);glVertexPointer(3,GL_FLOAT,sizeof(vertex),v);glDrawElements(GL_TRIANGLES,3,GL_UNSIGNED_SHORT,i16);glFinish();if(!ck(glGetError()==GL_NO_ERROR))return false;
 for(unsigned mode=0;mode<2;++mode){auto&d=c.draw[mode];glClearColor(mode?1.0f:0.0f,0,mode?0.0f:1.0f,1);glClear(GL_COLOR_BUFFER_BIT);glFinish();wrap_t before={},after={};if(!ck(snap(before)&&before.nominal==nominal))return false;glDrawElements(GL_TRIANGLES,mode?B*120:B*240,mode?GL_UNSIGNED_INT:GL_UNSIGNED_SHORT,mode?(const void*)i32:(const void*)i16);glFinish();if(!ck(glGetError()==GL_NO_ERROR&&snap(after)&&after.blocks>before.blocks&&bytes(after)>=bytes(before)&&bytes(after)-bytes(before)<=UINT32_MAX&&after.attempts>=before.attempts))return false;d.bytes=(uint32_t)(bytes(after)-bytes(before));d.blocks=after.blocks-before.blocks;d.wraps=after.attempts-before.attempts;d.olds=after.old_matches-before.old_matches;d.heads=after.head_matches-before.head_matches;d.peak=after.peak_end;d.maxblock=after.max_block;if(!ck(d.bytes>=181516u&&d.blocks>=376&&d.wraps==d.olds&&d.wraps==d.heads&&(nominal==128u*1024u?d.wraps>0:d.wraps==0)))return false;
 for(unsigned b=0;b<B;++b){if(!ck(pixel(mx(b),my(b),0xffffffu)))return false;++d.markers;if(!ck(pixel(mx(b)+11,my(b),mode?0x0000ffu:0xff0000u)))return false;++d.backgrounds;}
 if(!ck(port_xbox_gl1_present(mode==0)))return false;++c.presents;}
 glDisableClientState(GL_VERTEX_ARRAY);glFinish();pbgl_free(v);glFinish();if(!ck(glGetError()==GL_NO_ERROR))return false;port_xbox_gl1_close();c.closed=port_xbox_gl1_free_pages();c.close_vbl=duke_pbkit_dual_state(6);c.close_dma=duke_pbkit_dual_state(7);if(!ck(!port_xbox_gl1_live()&&!duke_pbgl_context_retained()&&!duke_pbkit_push_allocation_bytes()&&c.close_vbl==1&&c.close_dma==1&&c.presents==2))return false;++r.cycles;return true;}
static int32_t cost(const volatile row_t&c){return (int32_t)c.before-(int32_t)c.opened;}static bool near(int32_t x,int32_t y){return x>=y-1&&x<=y+1;}
int main(){bool ok=ck(port_xbox_system_start());const unsigned sizes[]={256u*1024u,256u*1024u,128u*1024u,256u*1024u};for(unsigned i=0;i<4&&ok;++i)ok=cycle(i,sizes[i]);if(ok){ok=ck(r.cycles==4&&r.row[1].backing-r.row[2].backing==32u*4096u&&near(cost(r.row[1])-cost(r.row[2]),32)&&near(cost(r.row[3])-cost(r.row[2]),32)&&near(cost(r.row[1]),cost(r.row[3])));for(unsigned j=0;j<2&&ok;++j)ok=ck(r.row[1].draw[j].bytes==r.row[2].draw[j].bytes&&r.row[2].draw[j].bytes==r.row[3].draw[j].bytes&&r.row[1].draw[j].blocks==r.row[2].draw[j].blocks&&r.row[2].draw[j].blocks==r.row[3].draw[j].blocks&&r.row[1].draw[j].peak>128u*1024u&&r.row[3].draw[j].peak>128u*1024u);for(unsigned i=1;i<4&&ok;++i)ok=ck(near((int32_t)r.row[i].closed,(int32_t)r.row[i].before));}r.status=ok?1:2;__atomic_store_n(&r.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
