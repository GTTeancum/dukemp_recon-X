#include <hal/video.h>
#include <xboxkrnl/xboxkrnl.h>
#include <windows.h>
#include <stdint.h>
/* Detached private-console preferences test, only the documented XC_VIDEO
   setting is read or changed; no title state, protected firmware or files. */
struct video_pref_receipt {uint32_t magic[4],version,size,seq,status,query,type,bytes,before,wanted,save,verify,after,encoder,modes,has720;};
__declspec(align(16)) volatile struct video_pref_receipt duke_video_pref={ {0x454b5544,0x46455250,0x30323756,0x54504352},1,sizeof(struct video_pref_receipt),0,0,0,0,0,0,0,0,0,0,0,0,0};
static void finish(uint32_t status){duke_video_pref.status=status;__atomic_store_n(&duke_video_pref.seq,2,__ATOMIC_RELEASE);for(;;)Sleep(1000);}
int main(void){
 ULONG type=0,n=0,v=0,verify_type=0,verify_n=0,after=0;
 __atomic_store_n(&duke_video_pref.seq,1,__ATOMIC_SEQ_CST);
 NTSTATUS st=ExQueryNonVolatileSetting(XC_VIDEO,&type,&v,sizeof(v),&n);
 duke_video_pref.query=(uint32_t)st;duke_video_pref.type=type;duke_video_pref.bytes=n;duke_video_pref.before=v;
 if(!NT_SUCCESS(st)||type!=4u||n!=sizeof(v))finish(10);
 ULONG want=(v|VIDEO_MODE_720P|VIDEO_WIDESCREEN)&~VIDEO_LETTERBOX;
 duke_video_pref.wanted=want;
 if(v!=want){
#ifndef DUKE_TEST_ALLOW_PRIVATE_VIDEO_WRITE
  finish(3); /* Read-only build: required preference is not active. */
#else
  st=ExSaveNonVolatileSetting(XC_VIDEO,type,&want,sizeof(want));duke_video_pref.save=(uint32_t)st;
  if(!NT_SUCCESS(st))finish(11);
  st=ExQueryNonVolatileSetting(XC_VIDEO,&verify_type,&after,sizeof(after),&verify_n);duke_video_pref.verify=(uint32_t)st;duke_video_pref.after=after;
  if(!NT_SUCCESS(st)||verify_type!=type||verify_n!=sizeof(after)||after!=want)finish(12);
  finish(2); /* Reboot the same disposable EEPROM before verification. */
#endif
 }
 duke_video_pref.after=v;
 DWORD enc=XVideoGetEncoderSettings();duke_video_pref.encoder=enc;
 VIDEO_MODE vm;void *ctx=NULL;uint32_t count=0,has=0;
 while(XVideoListModes(&vm,32,60,&ctx)){if(++count>64)finish(13);if(vm.width==1280&&vm.height==720&&vm.bpp==32&&vm.refresh==60)has=1;}
 duke_video_pref.modes=count;duke_video_pref.has720=has;
 if(!(enc&VIDEO_MODE_720P)||!has)finish(14);
 finish(1);
 return 0;
}
