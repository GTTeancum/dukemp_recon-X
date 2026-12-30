#include <windows.h>
#include <stdint.h>
extern int duke_numeric_check(volatile uint32_t *);
volatile uint32_t duke_numeric_receipt[12]={0x454b5544,0x554e4d50,0x314b434d,0x54504352,1,48};
int main(void){duke_numeric_receipt[7]=duke_numeric_check(&duke_numeric_receipt[8]);__atomic_store_n(&duke_numeric_receipt[6],1u,__ATOMIC_RELEASE);while(1)Sleep(1000);}
