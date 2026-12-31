#include <windows.h>
#include <xboxkrnl/xboxkrnl.h>
#include <stdint.h>
#include <string.h>
#ifndef DUKEMP_PRIMARY_STACK_BYTES
#error explicit diagnostic stack A/B required
#endif
#if DUKEMP_PRIMARY_STACK_BYTES != 2097152 && DUKEMP_PRIMARY_STACK_BYTES != 1572864 && DUKEMP_PRIMARY_STACK_BYTES != 1310720 && DUKEMP_PRIMARY_STACK_BYTES != 1179648
#error unsupported diagnostic stack setting
#endif
enum { OUTER_BYTES=348508,INNER_BYTES=195968 };
volatile uint32_t duke_stack_receipt[26]={0x454b5544,0x4b545350,2,104,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,DUKEMP_PRIMARY_STACK_BYTES,0,0,0,0,DUKEMP_PRIMARY_STACK_BYTES/4096};
static uintptr_t lo,hi;
static int within(const volatile unsigned char *p,size_t n){uintptr_t a=(uintptr_t)p;return a>=lo&&a<hi&&n<=hi-a;}
static __attribute__((noinline)) int inner(void){volatile unsigned char b[INNER_BYTES];duke_stack_receipt[12]=(uintptr_t)&b[0];duke_stack_receipt[13]=(uintptr_t)&b[sizeof(b)-1];if(!within(b,sizeof b))return 1;for(size_t i=0;i<sizeof b;i+=4096)b[i]=(unsigned char)((i>>12)^0x5a);b[sizeof b-1]=0x33;for(size_t i=0;i<sizeof b;i+=4096)if(b[i]!=(unsigned char)((i>>12)^0x5a))return 2;return b[sizeof b-1]!=0x33;}
static __attribute__((noinline)) int outer(void){volatile unsigned char b[OUTER_BYTES];duke_stack_receipt[10]=(uintptr_t)&b[0];duke_stack_receipt[11]=(uintptr_t)&b[sizeof(b)-1];if(!within(b,sizeof b))return 3;for(size_t i=0;i<sizeof b;i+=4096)b[i]=(unsigned char)((i>>12)^0xa5);b[sizeof b-1]=0x77;int n=inner();if(n)return 4+n;for(size_t i=0;i<sizeof b;i+=4096)if(b[i]!=(unsigned char)((i>>12)^0xa5))return 8;return b[sizeof b-1]!=0x77?9:0;}
int main(void){
    volatile uint32_t local=0;PKTHREAD t=KeGetCurrentThread();
    lo=(uintptr_t)t->StackLimit;hi=(uintptr_t)t->StackBase;
    duke_stack_receipt[5]=lo;duke_stack_receipt[6]=hi;duke_stack_receipt[7]=hi>lo?hi-lo:0;
    duke_stack_receipt[8]=(uintptr_t)&local;duke_stack_receipt[9]=GetCurrentThreadId();
    int status=0;
    if(hi<=lo||hi-lo!=DUKEMP_PRIMARY_STACK_BYTES||!within((volatile unsigned char *)&local,sizeof local)||(lo&4095)||(hi&4095))status=10;
    else for(uintptr_t p=lo;p<hi;p+=4096){if((MmQueryAddressProtect((void *)p)&0xff)!=PAGE_READWRITE){status=11;break;}duke_stack_receipt[14]++;}
    MM_STATISTICS m;memset(&m,0,sizeof m);m.Length=sizeof m;
    if(NT_SUCCESS(MmQueryStatistics(&m))){duke_stack_receipt[15]=m.TotalPhysicalPages;duke_stack_receipt[16]=m.AvailablePages;}
    else if(!status)status=12;
    if(!status)status=outer();
    memset(&m,0,sizeof m);m.Length=sizeof m;
    if(NT_SUCCESS(MmQueryStatistics(&m)))duke_stack_receipt[17]=m.AvailablePages;
    else if(!status)status=12;
    duke_stack_receipt[18]=GetCurrentThreadId();
    if(!status){
        uintptr_t oa=duke_stack_receipt[10],ob=duke_stack_receipt[11],ia=duke_stack_receipt[12],ib=duke_stack_receipt[13];
        int frames=oa>=lo&&ob>=oa&&ob<hi&&ob-oa+1==OUTER_BYTES&&ia>=lo&&ib>=ia&&ib<hi&&ib-ia+1==INNER_BYTES&&ib<oa;
        duke_stack_receipt[23]=(uint32_t)frames;
        if(!frames||duke_stack_receipt[9]!=duke_stack_receipt[18]||duke_stack_receipt[14]!=duke_stack_receipt[25])status=13;
        else {
            uintptr_t depth=hi-ia;
            duke_stack_receipt[21]=(uint32_t)depth;duke_stack_receipt[22]=(uint32_t)(ia-lo);
            duke_stack_receipt[24]=(uint32_t)(depth>0&&depth<(hi-lo)/2);
            if(!duke_stack_receipt[24])status=14;
        }
    }
    duke_stack_receipt[19]=status;
    __atomic_store_n(&duke_stack_receipt[4],1,__ATOMIC_RELEASE);
    for(;;)Sleep(1000);
}
