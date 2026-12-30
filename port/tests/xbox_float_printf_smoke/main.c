// Isolated actual native formatter. No game content, only numeric fixtures.
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
volatile uint32_t duke_float_printf_receipt[12]={0x454b5544,0x54414f4c,0x314d5346,0x54504352,1,48};
static int check(void) {
    char b[256];
    if(snprintf(b,sizeof b,"%f",123.25)!=10||strcmp(b,"123.250000"))return 1;
    duke_float_printf_receipt[8]=1;
    if(snprintf(b,sizeof b,"%f %d %s",1.25,7,"ok")!=13||strcmp(b,"1.250000 7 ok"))return 2;
    duke_float_printf_receipt[8]=2;
    if(snprintf(b,sizeof b,"%+08.2f",-1.25)!=8||strcmp(b,"-0001.25"))return 3;
    duke_float_printf_receipt[8]=3;
    if(snprintf(b,sizeof b,"%.02f %.0f %.0f",2.125,2.5,3.5)!=8||strcmp(b,"2.12 2 4"))return 4;
    duke_float_printf_receipt[8]=4;
    if(snprintf(b,sizeof b,"%g %g %g",1.25,10000000.0,0.0000125)!=19||strcmp(b,"1.25 1e+07 1.25e-05"))return 5;
    duke_float_printf_receipt[8]=5;
    if(snprintf(b,sizeof b,"%.2e",1234.0)!=8||strcmp(b,"1.23e+03"))return 6;
    duke_float_printf_receipt[8]=6;
    if(snprintf(b,sizeof b,"%#.0f %.1f",2.0,-0.0)!=7||strcmp(b,"2. -0.0"))return 7;
    duke_float_printf_receipt[8]=7;
    if(snprintf(b,sizeof b,"< %g %g %g >",1.25,-2.5,.375)!=19||strcmp(b,"< 1.25 -2.5 0.375 >"))return 8;
    duke_float_printf_receipt[8]=8;
    if(snprintf(b,5,"%f",123.25)!=10||strcmp(b,"123."))return 9;
    duke_float_printf_receipt[8]=9;
    return 0;
}
int main(void){duke_float_printf_receipt[7]=check();__atomic_store_n(&duke_float_printf_receipt[6],1u,__ATOMIC_RELEASE);while(1)Sleep(1000);}
