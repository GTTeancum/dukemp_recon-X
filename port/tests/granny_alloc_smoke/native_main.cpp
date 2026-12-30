#include <windows.h>
#include <stdint.h>
#include "xbox_system.h"
extern "C" int duke_granny_alloc_check(volatile uint32_t *);
extern "C" {
volatile uint32_t duke_granny_receipt[40]={0x454b5544,0x4e415247,0x314c4c41,0x54504352,1,160};
}
int main(){duke_granny_receipt[7]=port_xbox_system_start()?duke_granny_alloc_check(duke_granny_receipt+8):99;__atomic_store_n(&duke_granny_receipt[6],1u,__ATOMIC_RELEASE);while(1)Sleep(1000);}
