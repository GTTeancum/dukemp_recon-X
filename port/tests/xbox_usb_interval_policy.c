/* Detached pure scheduling arithmetic, no USB device or game source. */
#include <assert.h>
#include <stdio.h>
#include <limits.h>
#include "../platform/xbox_usb_interval.h"

static unsigned original_bucket(unsigned x) {
    unsigned b=1;
    while (b<32 && 2*b<=x) b*=2;
    return b;
}
int main(void) {
    unsigned checks=0;
#define CK(x) do { assert(x); ++checks; } while(0)
    for(unsigned d=0;d<256;++d) for(unsigned j=0;j<4;++j) {
        unsigned x=duke_xbox_hid_read_interval((uint8_t)d);
        CK(x==(2*d>255?255:2*d));
        CK(duke_xbox_ohci_interrupt_interval((uint8_t)d,(int)x)==(x?x:d));
        CK(original_bucket(x)==original_bucket(2*d));
        CK(duke_xbox_ohci_interrupt_interval((uint8_t)d,0)==d);
        CK(duke_xbox_ohci_interrupt_interval((uint8_t)d,-1)==d);
        CK(duke_xbox_ohci_interrupt_interval((uint8_t)d,256)==d);
        if(d>=1 && d<=127) CK(x==(uint8_t)(2*d));
    }
    const int values[]={INT_MIN,-1,0,1,31,32,127,128,254,255,256,INT_MAX};
    for(unsigned d=0;d<256;++d) for(unsigned j=0;j<sizeof(values)/sizeof(values[0]);++j) {
        int q=values[j];unsigned expected=q>=1&&q<=255?(unsigned)q:d;
        CK(duke_xbox_ohci_interrupt_interval((uint8_t)d,q)==expected);
    }
    printf("USB interval policy PASS %u checks\n",checks);
}
