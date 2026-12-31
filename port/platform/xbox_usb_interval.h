#ifndef DUKEMP_XBOX_USB_INTERVAL_H
#define DUKEMP_XBOX_USB_INTERVAL_H
#include <stdint.h>

/* Keep a descriptor immutable. Preserve the original HID read's intended
 * doubled polling interval without narrowing/wrapping the calculation.
 * OHCI's existing scheduling tree saturates at interval 32. The retained
 * ED interval is uint8_t; saturation at its representable maximum keeps
 * the same effective scheduling bucket for large valid descriptors.
 * Descriptor zero is not admitted as a valid keyboard by our fixture;
 * its original zero behavior remains unchanged here. */
static inline uint8_t duke_xbox_hid_read_interval(uint8_t descriptor)
{
    unsigned doubled=2u*(unsigned)descriptor;
    return doubled>255u ? (uint8_t)255u : (uint8_t)doubled;
}

/* The pinned SDK alloc_utr zero-initializes the existing interval field.
 * Only HID read opts into a nonzero override; other callers use the
 * original endpoint descriptor. Both lookup and stored ED take this value. */
static inline uint8_t duke_xbox_ohci_interrupt_interval(uint8_t descriptor,int requested)
{
    return requested>0 && requested<=255 ? (uint8_t)requested : descriptor;
}
#endif
