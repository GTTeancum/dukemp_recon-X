// Only standalone native diagnostics enable this read-only callback receipt.
#ifndef DUKEMP_XBOX_AUDIO_RECEIPT_H
#define DUKEMP_XBOX_AUDIO_RECEIPT_H
#include <stdint.h>
struct port_xbox_audio_receipt_t {
    uint32_t device, rate, format, channels, block_samples, callbacks,
             frames, nonzero_samples;
};
#if defined(DUKEMP_XBOX_AUDIO_DIAGNOSTIC)
void port_xbox_audio_receipt(port_xbox_audio_receipt_t *out);
#endif
#endif
