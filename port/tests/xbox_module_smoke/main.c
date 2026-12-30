#include <stdint.h>
#include <hal/debug.h>
#include <hal/video.h>
#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
extern int fixture_check(void);
extern volatile unsigned fixture_receipt[8];
/* Receipt for this self-owned synthetic test, never a game state. */
volatile unsigned module_smoke_result[18]={0x444d4f44u,1u,72u,0u};
int main(void){
    if(!XVideoSetMode(640,480,32,REFRESH_DEFAULT))return 1;
    module_smoke_result[3]=1;
    int st=fixture_check();
    debugPrint("DUKE MODULE CTOR SMOKE (NO GAME)\n%s %d\n",st?"HOLD":"PASS",st);
    for(unsigned i=0;i<8;i++){module_smoke_result[5+i]=fixture_receipt[i];debugPrint("%u ",fixture_receipt[i]);}
    module_smoke_result[4]=(unsigned)st;
    module_smoke_result[13]=(unsigned)(uintptr_t)XVideoGetFB();
    module_smoke_result[14]=(unsigned)MmGetPhysicalAddress(XVideoGetFB());
    module_smoke_result[15]=640;module_smoke_result[16]=480;module_smoke_result[17]=32;
    module_smoke_result[3]=2;
    for(;;)Sleep(1000);
}
