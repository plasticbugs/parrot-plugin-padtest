// TinyUSB configuration for paddiag: sdk/cvpad_tusb's (what the emulator
// plugins' pads get), and TinyUSB's own complaints into the screen's log.
#pragma once
#include "../../sdk/cvpad_tusb/tusb_config.h"

int paddiag_printf(const char *fmt, ...);
#define CFG_TUSB_DEBUG_PRINTF paddiag_printf

// each USB interrupt's status, before the host driver handles it (sdk/tinyusb hcd_rp2040.c): the errors it clears
#include <stdint.h>
void paddiag_usb_irq(uint32_t ints);
#define CFG_TUH_RP2_IRQ_HOOK(ints) paddiag_usb_irq(ints)
