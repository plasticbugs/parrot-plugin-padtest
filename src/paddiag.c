// paddiag -- what the cart's USB host sees of a game pad, as text on the TV
// (PADTEST.CVP). It runs sdk/cvpad exactly as the emulator plugins do, and
// shows what cvpad knows, so a pad that isn't read in a game can be read
// out here, line by line:
//
//    0  PAD TEST IRQ 2.0US/MS M9   123S   the USB interrupt's time: on
//                                         average a millisecond, and its
//                                         longest (us), in the last second;
//                                         seconds running
//    1  ATT 3 REM 1 EP 0 CH 2 0.05MS      attach / remove events from the
//                                         port and the hubs; answers from
//                                         the hubs' status endpoints;
//                                         changes the port polls found
//                                         (sdk/tinyusb hub.c); the task's
//                                         longest run
//    2  A1 057E:2009 1IF L41              the newest device: address,
//    3  0:030000 81I01O                   VID:PID, interfaces, the length of
//    4                                    its configuration; then each
//                                         interface: number, class subclass
//                                         protocol, its endpoints (address,
//                                         I interrupt B bulk S isochronous)
//    5  HUB A9 P2 0103 0000 #12 R0 L0     its hub port as the last poll read
//                                         it: status, change bits, polls,
//                                         the times hub.c took the port as
//                                         replugged by its status alone, the
//                                         ports it gave up on (L: three
//                                         disables in 10 s, no report)
//    6  P1 SWITCH 1.0 READY T1 R0         pad 1: driver, address.interface;
//                                         a Switch pad's step, tries at it,
//                                         times it started over (a Switch 2
//                                         Pro, SW2: its start's step, T its
//                                         starts since it last worked; a HID pad:
//                                         VID:PID, its report descriptor's
//                                         length and CRC, K: the one kept
//                                         for it; an Xbox pad: its kind,
//                                         VID:PID, the light it was given;
//                                         a pad the firmware's pad table
//                                         has: T: and its entry's name, its
//                                         start's step, S1 S2 ... RUN, X
//                                         given up on, NOCAL not calibrated)
//    9  RPT 125/S GAP  9MS AGE  2MS       reports a second; the longest
//                                         gap between two in that second;
//                                         the newest one's age now
//   10  30:1234 21:5 81:3 ?:0             reports by kind (a HID pad: OK
//                                         read as its state, ? not; an Xbox
//                                         pad: OK its state, PR presence,
//                                         GIP others it knows, ? unknown; a
//                                         Switch 2 Pro: 09 its state, RE its
//                                         start's replies on the bulk
//                                         endpoint, ? others; L its light;
//                                         a table pad: T the table's
//                                         revision, OK its state, RE the
//                                         start's replies, ? others)
//   11  ST 11111111 0.43S E0 F0 B0        the Switch start: tries at each
//                                         of its 8 steps (X: given up, .:
//                                         not reached), how long it took;
//                                         E empty reports, F receives
//                                         refused, B sends refused (a HID
//                                         or Xbox pad: X receives failed, S
//                                         of them stalled; an Xbox pad's
//                                         start step, packets sent, and R
//                                         the times it started over; a
//                                         Switch 2 Pro: the start's length,
//                                         O commands sent, E bulk transfers
//                                         failed, B sends refused, ? replies
//                                         not the step's; NR replies that
//                                         never came, and the last one's step;
//                                         a table pad the same, by step number)
//   19  P2 -  PAD TABLE 1                 pad 2 in one line; with none, the
//                                         pad table the firmware handed over
//                                         (its revision), or NO PAD TABLE
//   12  40:30A1810000...                  the last report: its length, then
//                                         its first 14 bytes, all in hex
//   13  BTN A B UP ...                    what was read from it (no button:
//                                         the sticks; a Switch 2 Pro's C, GL
//                                         and GR too, which games don't get)
//   12-18  the USB transfers of pad 1's device (the newest device's
//          when there is no pad 1): where its reports stop
//   12  A1 FS MODE EPX  1:SLOT 2:EPX      speed (LS FS HS); how the pad's
//                                         interrupt IN endpoint is polled:
//                                         on EPX at its bInterval, as the
//                                         host driver polls every interrupt
//                                         endpoint, or (SLOT, to compare) by
//                                         the controller's interrupt endpoint
//                                         poller, which the driver no longer
//                                         uses and Pad Test drives itself.
//                                         Keypad 1 or 2 picks, and replugs
//                                         the pads so it takes effect
//   13  IN 81 M32 I4 SLOT1 ON A1E1 IV3    its first interrupt IN endpoint:
//                                         address, max packet, bInterval,
//                                         EPX or the slot: its enable,
//                                         programmed address, endpoint and
//                                         interval (P: preamble)
//   14  BUF 0420 AV D0 L32 BS 0           the slot's buffer control: AV
//                                         armed, FU full, D0/D1, its length;
//                                         BS buffer statuses the slot raised
//                                         (EPX: its buffer control as it is
//                                         now, whoever's, and EPX's statuses)
//   15  ARM 12 NO 0 CB 0 LAST NONE        receives armed, refused; the
//                                         driver's callbacks; the last result
//   16  OK 0 0B STALL 0 FAIL 0 ?0         completions by result, with the
//                                         bytes the OK ones brought
//   17  NAK 83/S TMO 0/S SEQ 0 ERR 0      milliseconds a second with a NAK
//                                         on the bus, RX timeouts a second,
//                                         DATA0/1 errors, CRC or bit errors
//   18  OUT 02 SLOT3 ARM 1 OK 1 F0        its first interrupt OUT endpoint
//   19  P2 HID 2.0 054C:0CE6 125/S        pad 2, in one line
//   20-23  123.4 PAD1 1.0 D203 SWITCH     the log's last four lines, each
//                                         with its time
//
// Devices: tuh_mount_cb() (any device, whatever its class) asks for its
// configuration descriptor and lists the interfaces. All USB work runs in
// cvpad's timer (cvpad.h); the loop here only draws. The transfers are
// counted where usbh meets the host driver (the linker wraps hcd_edpt_open,
// hcd_edpt_xfer, hcd_device_close and hcd_event_handler: CMakeLists.txt),
// each interrupt seen by CFG_TUH_RP2_IRQ_HOOK (tusb_config.h) and timed
// from there to a handler of Pad Test's that runs after the driver's (the
// core's cycle counter), and the NAKs by reading the controller's
// SIE_STATUS every millisecond.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "hardware/structs/m33.h"
#include "hardware/structs/usb.h"
#include "hardware/structs/usb_dpram.h"
#include "tusb.h"
#include "host/hcd.h"
#include "host/hub.h"

#include "cvkernel.h"
#include "cvpad.h"
#include "cvpadtab.h"
#include "cvscreen.h"
#include "handoff.h"
#include "../../midihello/mailbox.h"
#include "rom_image.h"
#include "sw2pro.h"
#include "swpro.h"
#include "xinput.h"

#if TUSB_VERSION_NUMBER < 2100
// TinyUSB 0.18 (PADTEST18) has a device's hub, port and speed as
// hcd_devtree_info_t, the same fields 0.21 calls tuh_bus_info_t
typedef hcd_devtree_info_t tuh_bus_info_t;
static bool tuh_bus_info_get(uint8_t daddr, tuh_bus_info_t *b) {
    if (!tuh_mounted(daddr)) return false;
    hcd_devtree_get_info(daddr, b);
    return true;
}
#endif

#define UI_US   50000                   // the screen is brought up to date this often
#define ROWS    24
#define LOGN    4

// ---- the log (written from the timer's interrupt) -----------------------------------
static char logs[LOGN][33];
static volatile uint32_t log_n;

static void log_line(const char *s) {
    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t ds = time_us_32() / 100000;
    char *l = logs[log_n % LOGN];
    snprintf(l, 33, "%3lu.%lu %s", (unsigned long)(ds / 10 % 1000), (unsigned long)(ds % 10), s);
    for (char *c = l; *c; c++)
        if (*c >= 'a' && *c <= 'z') *c = (char)(*c - 'a' + 'A');
    log_n = log_n + 1;
    restore_interrupts(irq);
}

static void logf_(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void logf_(const char *fmt, ...) {
    char b[64];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    log_line(b);
}

// TinyUSB's own lines (CFG_TUSB_DEBUG 1: failed asserts and errors), a line
// at a time, a path cut to its file
int paddiag_printf(const char *fmt, ...) {
    static char cur[96];
    static unsigned n;
    char tmp[128];
    va_list ap;
    va_start(ap, fmt);
    int k = vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    if (k < 0) return k;
    if (k >= (int)sizeof tmp) k = sizeof tmp - 1;
    const uint32_t irq = save_and_disable_interrupts();
    for (int i = 0; i < k; i++) {
        char c = tmp[i];
        if (c == '\r') continue;
        if (c != '\n') {
            if (n < sizeof cur - 1) cur[n++] = c;
            continue;
        }
        cur[n] = 0;
        n = 0;
        const char *s = strrchr(cur, '/');
        if (cur[0]) log_line(s ? s + 1 : cur);
    }
    restore_interrupts(irq);
    return k;
}

// ---- the devices ------------------------------------------------------------------
typedef struct {
    uint8_t daddr;                      // 0: none
    uint16_t vid, pid, total;           // its configuration's wTotalLength
    uint8_t nif;
    bool have;                          // its interfaces are read
    char ifs[2][33];
} udev_t;
static udev_t devs[2];                   // [0] the newest
static uint8_t want_daddr;              // a configuration to ask for (the control pipe was busy)
static uint8_t cfg_buf[512] __attribute__((aligned(4)));
static volatile uint32_t n_attach, n_remove, n_hub_ep, n_hub_change;
static volatile uint32_t n_replug;      // ports hub.c took as replugged by their status alone
static volatile uint32_t replug_want;   // devices (bit = address) to replug, so a new mode takes effect
static volatile bool retry_want;        // the ports hub.c gave up on, to be tried again (a new mode)
static volatile uint32_t n_left;        // ports hub.c gave up on
static void sie_sample(void);
static void replug_task(void);

static udev_t *dev_of(uint8_t daddr) {
    for (int i = 0; i < 2; i++)
        if (devs[i].daddr == daddr) return &devs[i];
    return NULL;
}

static void cfg_cb(tuh_xfer_t *x) {
    udev_t *d = dev_of((uint8_t)x->user_data);
    if (!d) return;
    if (x->result != XFER_RESULT_SUCCESS) {
        logf_("A%u CONFIGURATION: NO ANSWER", d->daddr);
        return;
    }
    const tusb_desc_configuration_t *c = (const tusb_desc_configuration_t *)cfg_buf;
    uint16_t total = tu_le16toh(c->wTotalLength);
    d->total = total;
    d->nif = c->bNumInterfaces;
    if (total > sizeof cfg_buf) total = sizeof cfg_buf;
    char *o = NULL;
    int line = -1, on_line = 0;
    for (const uint8_t *p = cfg_buf; p + 2 <= cfg_buf + total && p[0] >= 2 && p + p[0] <= cfg_buf + total; p += p[0]) {
        if (p[1] == TUSB_DESC_INTERFACE && p[0] >= 9 && p[3] == 0) {     // (alternate setting 0)
            if (line < 0 || on_line == 2 || (o && o - d->ifs[line] > 16)) {
                if (++line >= 2) break;
                o = d->ifs[line];
                on_line = 0;
            }
            if (on_line) *o++ = ' ';
            o += snprintf(o, (size_t)(d->ifs[line] + 33 - o), "%u:%02X%02X%02X", p[2], p[5], p[6], p[7]);
            on_line++;
        } else if (p[1] == TUSB_DESC_ENDPOINT && p[0] >= 7 && o && line >= 0 && line < 2) {
            static const char kind[] = "CSBI";
            o += snprintf(o, (size_t)(d->ifs[line] + 33 - o), " %02X%c", p[2], kind[p[3] & 3]);
        }
        if (o && o > d->ifs[line] + 32) o = d->ifs[line] + 32;
    }
    d->have = true;
}

static void ask_cfg(uint8_t daddr) {
    if (tuh_descriptor_get_configuration(daddr, 0, cfg_buf, sizeof cfg_buf, cfg_cb, daddr)) want_daddr = 0;
    else want_daddr = daddr;
}

// (in cvpad's timer, after TinyUSB's work)
static void slot_check(void);
static void tick(void) {
    sie_sample();
    slot_check();
    if (retry_want) {
        retry_want = false;
#if TUSB_VERSION_NUMBER >= 2100
        tuh_hub_retry_ports();
#endif
    }
    if (want_daddr) ask_cfg(want_daddr);
    else if (replug_want) replug_task();
}

void tuh_mount_cb(uint8_t daddr) {
    devs[1] = devs[0];
    memset(&devs[0], 0, sizeof devs[0]);
    devs[0].daddr = daddr;
    tuh_vid_pid_get(daddr, &devs[0].vid, &devs[0].pid);
    logf_("MOUNT A%u %04X:%04X", daddr, devs[0].vid, devs[0].pid);
    ask_cfg(daddr);
}

void tuh_umount_cb(uint8_t daddr) {
    logf_("UNMOUNT A%u", daddr);
    udev_t *d = dev_of(daddr);
    if (d) d->daddr = 0;
    if (want_daddr == daddr) want_daddr = 0;
}

// the hub's start (sdk/tinyusb hub.c): how many ports and the wait, then each port's status and change bits
// (status bit 0: a device is there; change bit 0: its connection changed)
void tuh_hub_scan_cb(uint8_t daddr, uint8_t port, uint16_t status, uint16_t change) {
    if (port == 0) logf_("HUB A%u %u PORTS, WAIT %uMS", daddr, status, change);
    else if (status == 0xFFFF && change == 0xFFFF) logf_("HUB A%u P%u NO ANSWER", daddr, port);
    else logf_("HUB A%u P%u %04X %04X%s", daddr, port, status, change, status & 1 ? " DEVICE" : "");
}

// what the hubs' status endpoints and port polls see (sdk/tinyusb hub.c says what each is)
void tuh_hub_diag_cb(uint8_t daddr, uint8_t what, uint32_t value) {
    switch (what) {
    case 1:
        if (n_hub_ep == 0) logf_("HUB A%u ENDPOINT ANSWERS %02X R%lu", daddr, (unsigned)(value & 0xFF),
                                 (unsigned long)(value >> 8));
        n_hub_ep = n_hub_ep + 1;
        break;
    case 2:
        n_hub_change = n_hub_change + 1;
        logf_("HUB A%u P%lu CHANGE %04lX", daddr, (unsigned long)(value >> 16), (unsigned long)(value & 0xFFFF));
        break;
    case 3: logf_("HUB A%u ENDPOINT NOT ARMED %lu", daddr, (unsigned long)value); break;
    case 4: logf_("HUB A%u CHANGE DROPPED", daddr); break;
    case 5:                             // a port taken as replugged (or unplugged) by its status alone
        n_replug = n_replug + 1;
        logf_("%s A%lu HUB A%u P%lu %04lX", value & 1 ? "REPLUG" : "UNPLUG", (unsigned long)(value >> 16 & 0xFF),
              daddr, (unsigned long)(value >> 24), (unsigned long)(value & 0xFFFF));
        break;
    case 6:                             // a port the hub kept disabling: its device taken away, the port left
        n_left = n_left + 1;
        logf_("PORT A%u P%lu ERRORS: LEFT", daddr, (unsigned long)(value >> 24));
        break;
    }
}

// each port status the hubs' polls read (sdk/tinyusb hub.c), for the pad's port's row
typedef struct {
    uint16_t status, change;
    uint32_t polls;
} hport_t;
static hport_t hports[CFG_TUH_HUB][16];

void tuh_hub_poll_cb(uint8_t daddr, uint8_t port, uint16_t status, uint16_t change) {
    const unsigned h = (unsigned)(daddr - 1 - CFG_TUH_DEVICE_MAX);
    if (h >= CFG_TUH_HUB || port >= 16) return;
    hports[h][port].status = status;
    hports[h][port].change = change;
    hports[h][port].polls++;
}

void tuh_event_hook_cb(uint8_t rhport, uint32_t eventid, bool in_isr) {
    (void)rhport;
    (void)in_isr;
    if (eventid == HCD_EVENT_DEVICE_ATTACH) n_attach = n_attach + 1;
    if (eventid == HCD_EVENT_DEVICE_REMOVE) n_remove = n_remove + 1;
}

// ---- the transfers ----------------------------------------------------------------
// Every interrupt endpoint of a device (not a hub), as usbh opens it: where it
// was put, and what came of the transfers on it. The linker sends usbh's calls
// to the host driver through these (CMakeLists.txt: --wrap).
typedef struct {
    uint8_t daddr, ep;                  // 0: free
    uint8_t interval;
    uint16_t mps;
    bool slot;                          // on the controller's poller (MODE SLOT), not on EPX
    volatile uint32_t arms, refused, ok, stall, failed, other, bytes;
    volatile uint8_t last;              // the last result, XFER_RESULT_*; 0xFF none yet
    volatile uint16_t last_len;
} tep_t;
static tep_t teps[16];
static volatile bool slot_mode;         // MODE SLOT: a pad's interrupt IN endpoint goes on the poller's slot

static tep_t *tep_of(uint8_t daddr, uint8_t ep) {
    for (unsigned i = 0; i < count_of(teps); i++)
        if (teps[i].daddr == daddr && teps[i].ep == ep) return &teps[i];
    return NULL;
}

// ---- MODE SLOT: the controller's interrupt endpoint poller, to compare --------------
// The host driver polls every interrupt endpoint on EPX at its bInterval (sdk/tinyusb VENDORED.md) and leaves the
// controller's poller unused. In MODE SLOT, Pad Test drives the poller itself for one endpoint, as the driver did up
// to Pad Test 0.1.9: the first interrupt IN endpoint of a device (not a hub) opened in the mode, in slot 1, its
// buffer the last 64 bytes of the controller's DPRAM. One packet a transfer. On the RP2350 a Logitech F310 behind
// a GL3523 hub had its port disabled a moment after each enumeration this way, and hub.c gives the port up after
// three (L on row 5). The completions are taken in the interrupt hook, before the driver's handler (which drops
// any buffer status but EPX's), or by the tick when one slipped in after the hook.
#define SLOT 1u
#define SLOT_BIT (1u << (2u * SLOT))     // its IN's bit in BUFF_STATUS
#define SLOT_BUF ((uint8_t *)(USBCTRL_DPRAM_BASE + USB_DPRAM_MAX - 64u))
static struct {
    uint8_t daddr, ep;                  // 0: nothing on the slot
    uint16_t mps;
    uint8_t pid;                        // the next DATA0/1
    uint8_t *buf;                       // the transfer armed, NULL if none
    uint16_t len;
} hs;

// (interrupts off)
static void slot_off(void) {
    hw_clear_bits(&usb_hw->int_ep_ctrl, 1u << SLOT);
    usb_hw->int_ep_addr_ctrl[SLOT - 1] = 0;
    usbh_dpram->int_ep_buffer_ctrl[SLOT - 1].ctrl = 0;
    hw_clear_bits(&usb_hw->buf_status, SLOT_BIT);
    hs.daddr = 0;
    hs.buf = NULL;
}

static void slot_open(uint8_t daddr, const tusb_desc_endpoint_t *d) {
    const uint32_t irq = save_and_disable_interrupts();
    slot_off();
    hs.daddr = daddr;
    hs.ep = d->bEndpointAddress;
    hs.mps = tu_edpt_packet_size(d);
    hs.pid = 0;
    const uint32_t interval = d->bInterval ? d->bInterval : 1u;
    usbh_dpram->int_ep_ctrl[SLOT - 1].ctrl = EP_CTRL_ENABLE_BITS | EP_CTRL_INTERRUPT_PER_BUFFER |
                                             (TUSB_XFER_INTERRUPT << EP_CTRL_BUFFER_TYPE_LSB) |
                                             (uint32_t)(SLOT_BUF - (uint8_t *)usbh_dpram) |
                                             (interval - 1u) << EP_CTRL_HOST_INTERRUPT_INTERVAL_LSB;
    const bool pre = tuh_speed_get(daddr) != hcd_port_speed_get(0);    // low speed behind a full-speed hub
    usb_hw->int_ep_addr_ctrl[SLOT - 1] = daddr | (uint32_t)tu_edpt_number(hs.ep) << USB_ADDR_ENDP1_ENDPOINT_LSB |
                                         (pre ? USB_ADDR_ENDP1_INTEP_PREAMBLE_BITS : 0u);
    restore_interrupts(irq);
}

// (interrupts off) one packet armed for the transfer in hs, and the slot polled
static void slot_arm(void) {
    const uint32_t bc = MIN(hs.len, hs.mps) | USB_BUF_CTRL_LAST | USB_BUF_CTRL_SEL |
                        (hs.pid ? USB_BUF_CTRL_DATA1_PID : 0u);
    io_rw_32 *r = &usbh_dpram->int_ep_buffer_ctrl[SLOT - 1].ctrl;
    *r = bc;
    busy_wait_at_least_cycles(12);      // (AVAILABLE last, as the driver writes it)
    *r = bc | USB_BUF_CTRL_AVAIL;
    hw_set_bits(&usb_hw->int_ep_ctrl, 1u << SLOT);
}

// (interrupts off) a packet the slot received, given to usbh as the driver gives a completion
static void slot_take(void) {
    const uint32_t bc = usbh_dpram->int_ep_buffer_ctrl[SLOT - 1].ctrl;
    hw_clear_bits(&usb_hw->buf_status, SLOT_BIT);
    if (!hs.daddr || !hs.buf || (bc & USB_BUF_CTRL_AVAIL) || !(bc & USB_BUF_CTRL_FULL)) return;   // (none armed)
    const uint16_t n = (uint16_t)MIN(bc & USB_BUF_CTRL_LEN_MASK, hs.len);
    memcpy(hs.buf, SLOT_BUF, n);
    hs.pid ^= 1u;
    hs.buf = NULL;
    usbh_dpram->int_ep_buffer_ctrl[SLOT - 1].ctrl = 0;
    hcd_event_xfer_complete(hs.daddr, hs.ep, n, XFER_RESULT_SUCCESS, true);
}

// (the tick) a completion the driver's handler dropped: it came after the hook had looked
static void slot_check(void) {
    if (!hs.buf) return;
    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t bc = usbh_dpram->int_ep_buffer_ctrl[SLOT - 1].ctrl;
    if (hs.buf && !(bc & USB_BUF_CTRL_AVAIL) && (bc & USB_BUF_CTRL_FULL)) slot_take();
    restore_interrupts(irq);
}

bool __real_hcd_edpt_open(uint8_t rhport, uint8_t daddr, const tusb_desc_endpoint_t *d);
bool __wrap_hcd_edpt_open(uint8_t rhport, uint8_t daddr, const tusb_desc_endpoint_t *d) {
    if (daddr == 0 || daddr > CFG_TUH_DEVICE_MAX) return __real_hcd_edpt_open(rhport, daddr, d);
    if (tu_edpt_number(d->bEndpointAddress) == 0) {     // a device's control pipe: a new device at daddr
        for (unsigned i = 0; i < count_of(teps); i++)
            if (teps[i].daddr == daddr) teps[i].daddr = 0;
        return __real_hcd_edpt_open(rhport, daddr, d);
    }
    if (d->bmAttributes.xfer != TUSB_XFER_INTERRUPT) return __real_hcd_edpt_open(rhport, daddr, d);
    tep_t *e = tep_of(daddr, d->bEndpointAddress);
    for (unsigned i = 0; !e && i < count_of(teps); i++)
        if (!teps[i].daddr) e = &teps[i];
    if (e) {
        memset(e, 0, sizeof *e);
        e->daddr = daddr;
        e->ep = d->bEndpointAddress;
        e->interval = d->bInterval;
        e->mps = tu_edpt_packet_size(d);
        e->last = 0xFF;
    }
    // (the driver opens it in any case: on the slot, the driver's endpoint is never given a transfer)
    if (slot_mode && !hs.daddr && tu_edpt_dir(d->bEndpointAddress) == TUSB_DIR_IN) {
        slot_open(daddr, d);
        if (e) e->slot = true;
    }
    return __real_hcd_edpt_open(rhport, daddr, d);
}

bool __real_hcd_edpt_xfer(uint8_t rhport, uint8_t daddr, uint8_t ep, uint8_t *buf, uint16_t len);
bool __wrap_hcd_edpt_xfer(uint8_t rhport, uint8_t daddr, uint8_t ep, uint8_t *buf, uint16_t len) {
    bool r;
    if (daddr && hs.daddr == daddr && hs.ep == ep) {
        const uint32_t irq = save_and_disable_interrupts();
        hs.buf = buf;
        hs.len = len;
        slot_arm();
        restore_interrupts(irq);
        r = true;
    } else {
        r = __real_hcd_edpt_xfer(rhport, daddr, ep, buf, len);
    }
    tep_t *e = daddr ? tep_of(daddr, ep) : NULL;
    if (e) {
        if (r) e->arms = e->arms + 1;
        else e->refused = e->refused + 1;
    }
    return r;
}

void __real_hcd_device_close(uint8_t rhport, uint8_t daddr);
void __wrap_hcd_device_close(uint8_t rhport, uint8_t daddr) {
    if (daddr && hs.daddr == daddr) {
        const uint32_t irq = save_and_disable_interrupts();
        slot_off();
        restore_interrupts(irq);
    }
    __real_hcd_device_close(rhport, daddr);
}

void __real_hcd_event_handler(hcd_event_t const *ev, bool in_isr);
void __wrap_hcd_event_handler(hcd_event_t const *ev, bool in_isr) {
    if (ev->event_id == HCD_EVENT_XFER_COMPLETE && ev->dev_addr) {
        tep_t *e = tep_of(ev->dev_addr, ev->xfer_complete.ep_addr);
        if (e) {
            const uint8_t r = ev->xfer_complete.result;
            if (r == XFER_RESULT_SUCCESS) {
                e->ok = e->ok + 1;
                e->bytes = e->bytes + ev->xfer_complete.len;
            } else if (r == XFER_RESULT_STALLED) {
                e->stall = e->stall + 1;
            } else if (r == XFER_RESULT_FAILED) {
                e->failed = e->failed + 1;
            } else {
                e->other = e->other + 1;
            }
            e->last = r;
            e->last_len = (uint16_t)ev->xfer_complete.len;
        }
    }
    __real_hcd_event_handler(ev, in_isr);
}

// each USB interrupt, before the host driver handles it (CFG_TUH_RP2_IRQ_HOOK, tusb_config.h): the errors it
// clears, the buffer statuses by slot (bit 2n: slot n's IN, 2n + 1 its OUT; bit 0 EPX), MODE SLOT's completions,
// and the time the interrupt starts (the core's cycle counter), which irq_end() takes after the driver's handler
static volatile uint32_t n_tmo, n_seq, bs_slot[16];
static volatile uint32_t irq_t0, irq_n, irq_cyc, irq_max;
static volatile bool irq_in;
void paddiag_usb_irq(uint32_t ints) {
    irq_t0 = m33_hw->dwt_cyccnt;
    irq_in = true;
    if (ints & USB_INTS_ERROR_RX_TIMEOUT_BITS) n_tmo = n_tmo + 1;
    if (ints & USB_INTS_ERROR_DATA_SEQ_BITS) n_seq = n_seq + 1;
    if (ints & USB_INTS_BUFF_STATUS_BITS) {
        const uint32_t b = usb_hw->buf_status;
        for (unsigned k = 0; k < 32; k++)
            if (b >> k & 1) bs_slot[k >> 1] = bs_slot[k >> 1] + 1;
        if (b & SLOT_BIT) slot_take();
    }
}

// the last of the USB interrupt's handlers (main() adds it after TinyUSB's): the interrupt's time, from the hook
static void irq_end(void) {
    if (!irq_in) return;
    irq_in = false;
    const uint32_t c = m33_hw->dwt_cyccnt - irq_t0;
    irq_n = irq_n + 1;
    irq_cyc = irq_cyc + c;
    if (c > irq_max) irq_max = c;
}

// each millisecond (the tick): the sticky SIE_STATUS bits the host driver doesn't use, read and cleared: a NAK
// (from any endpoint: a hub's status endpoint NAKs too), and CRC, bit-stuff or overflow errors
static volatile uint32_t nak_ms, err_ms;
static void sie_sample(void) {
    const uint32_t m = USB_SIE_STATUS_NAK_REC_BITS | USB_SIE_STATUS_CRC_ERROR_BITS | USB_SIE_STATUS_BIT_STUFF_ERROR_BITS |
                       USB_SIE_STATUS_RX_OVERFLOW_BITS;
    const uint32_t st = usb_hw->sie_status & m;
    if (!st) return;
    if (st & USB_SIE_STATUS_NAK_REC_BITS) nak_ms = nak_ms + 1;
    if (st & ~USB_SIE_STATUS_NAK_REC_BITS) err_ms = err_ms + 1;
    hw_clear_bits(&usb_hw->sie_status, st);     // (as the host driver clears its own)
}

static void replugged(tuh_xfer_t *x) {
    if (x->result != XFER_RESULT_SUCCESS) logf_("HUB A%u P%u: NOT DISABLED", x->daddr, (unsigned)x->setup->wIndex);
}

// a device behind a hub is replugged by disabling its port: hub.c's poll finds the port connected but disabled,
// takes it as an unplug and a plug, and enumerates the device again (with the endpoints in the new mode)
static void replug_task(void) {
    for (uint8_t a = 1; a <= CFG_TUH_DEVICE_MAX; a++) {
        if (!(replug_want >> a & 1)) continue;
        tuh_bus_info_t b;
        if (!tuh_mounted(a) || !tuh_bus_info_get(a, &b) || !b.hub_addr) {
            if (tuh_mounted(a)) logf_("A%u NOT ON A HUB: REPLUG IT", a);
            replug_want &= ~(1u << a);
            continue;
        }
        if (hub_port_clear_feature(b.hub_addr, b.hub_port, HUB_FEATURE_PORT_ENABLE, replugged, 0))
            replug_want &= ~(1u << a);
        return;                         // one a tick
    }
}

// (the loop) the mode for the next enumerations; the pads are replugged, and ports hub.c gave up on tried again
static void set_mode(bool slot) {
    slot_mode = slot;
    uint32_t want = 0;
    for (uint8_t a = 1; a <= CFG_TUH_DEVICE_MAX; a++)
        if (tuh_mounted(a)) want |= 1u << a;
    replug_want = want;
    retry_want = true;
    logf_("MODE %s: REPLUGGING", slot ? "SLOT" : "EPX");
}

// the poller's slot this endpoint is on (MODE SLOT), 0 if none
static unsigned slot_of(uint8_t daddr, uint8_t ep) {
    return daddr && hs.daddr == daddr && hs.ep == ep ? SLOT : 0;
}

// the first interrupt endpoint of a device in a direction
static const tep_t *first_ep(uint8_t daddr, bool in) {
    for (unsigned i = 0; i < count_of(teps); i++)
        if (teps[i].daddr == daddr && (tu_edpt_dir(teps[i].ep) == TUSB_DIR_IN) == in) return &teps[i];
    return NULL;
}

static const char *result_name(uint8_t r) {
    switch (r) {
    case XFER_RESULT_SUCCESS: return "OK";
    case XFER_RESULT_FAILED: return "FAIL";
    case XFER_RESULT_STALLED: return "STALL";
    case XFER_RESULT_TIMEOUT: return "TMO";
    case 0xFF: return "NONE";
    default: return "?";
    }
}

// ---- the screen -------------------------------------------------------------------
static cvs_t scr;
static uint8_t list[CVS_LIST_MAX];
static char row[ROWS][33], shown[ROWS][33];
static uint8_t colour[ROWS], shown_colour[ROWS];

static void rowf(int r, uint8_t col, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
static void rowf(int r, uint8_t col, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(row[r], sizeof row[r], fmt, ap);
    va_end(ap);
    colour[r] = col;
}

static uint32_t rate[CVPAD_MAX], rate_last[CVPAD_MAX], gap_shown[CVPAD_MAX], rate_at;
static uint32_t nak_rate, nak_last, tmo_rate, tmo_last;
static uint32_t irq_n_last, irq_cyc_last, irq_us_s, irq_max_us;   // the USB interrupt in the last second

static const char *const xi_name[] = {"?", "X360", "X360W", "XONE", "XBOX"};

// a table pad's step: RUN, NOCAL (started, a stick it needs not calibrated), X (given up on), S1 S2 ...
static const char *pt_state(const cvpad_info_t *i, char *b, int n) {
    if (i->step == CVPT_STEP_RUN) return i->calibrated ? "RUN" : "NOCAL";
    if (i->step == CVPT_STEP_GAVE_UP) return "X";
    snprintf(b, (size_t)n, "S%u", i->step + 1);
    return b;
}

// pad 2, in one line (with none: the firmware's pad table)
static void pad_line(int n, int r) {
    cvpad_info_t i;
    if (!cvpad_info(n, &i)) {
        const uint8_t *t = cvpt_table();
        if (t) rowf(r, C_GRAY, "P%d -  PAD TABLE %u", n + 1, cvpt_u16(t + 16));
#if TUSB_VERSION_NUMBER >= 2100
        else rowf(r, C_GRAY, "P%d -  NO PAD TABLE", n + 1);
#else
        else rowf(r, C_GRAY, "P%d -  NO PAD TABLE IN 0.18", n + 1);   // (cvpad reads none with TinyUSB 0.18)
#endif
        return;
    }
    if (i.driver == CVPAD_TABLE) {      // T: and the entry's name: the firmware's table took it
        char b[8];
        const char *st = pt_state(&i, b, sizeof b);
        if (i.step == CVPT_STEP_RUN)
            rowf(r, i.states ? C_LGREEN : C_LYELLOW, "P%d T:%s %u.%u %lu/S", n + 1, cvpad_kind(n), i.daddr, i.idx,
                 (unsigned long)rate[n]);
        else
            rowf(r, i.step == CVPT_STEP_GAVE_UP ? C_LRED : C_LYELLOW, "P%d T:%s %s T%u", n + 1, cvpad_kind(n), st,
                 i.tries);
        return;
    }
    if (i.driver == CVPAD_SWITCH2 && i.step != SW2PRO_RUN) {      // its start, while it isn't done
        rowf(r, i.step == SW2PRO_GAVE_UP ? C_LRED : C_LYELLOW, "P%d SW2 %u.%u %.11s T%u R%lu", n + 1, i.daddr, i.idx,
             sw2pro_step_name(i.step), i.tries, (unsigned long)i.restarts);
        return;
    }
    const char *kind = i.driver == CVPAD_SWITCH    ? "SWITCH"
                       : i.driver == CVPAD_SWITCH2 ? "SW2"
                       : i.driver == CVPAD_XINPUT  ? xi_name[i.xtype < 5 ? i.xtype : 0]
                                                   : "HID";
    rowf(r, i.states ? C_LGREEN : C_LYELLOW, "P%d %s %u.%u %04X:%04X %lu/S", n + 1, kind, i.daddr, i.idx, i.vid, i.pid,
         (unsigned long)rate[n]);
}

// the transfers of a device's interrupt endpoints (rows 12-18)
static void usb_rows(uint8_t daddr, uint32_t cb) {
    if (!daddr) {
        rowf(12, C_WHITE, "MODE %s  1:SLOT 2:EPX", slot_mode ? "SLOT" : "EPX");
        for (int r = 13; r <= 18; r++) rowf(r, C_GRAY, "%s", "");
        rowf(17, C_WHITE, "NAK %lu/S TMO %lu/S SEQ %lu ERR %lu", (unsigned long)nak_rate, (unsigned long)tmo_rate,
             (unsigned long)n_seq, (unsigned long)err_ms);
        return;
    }
    tuh_bus_info_t b;
    tuh_bus_info_get(daddr, &b);
    static const char *const speed[] = {"FS", "LS", "HS"};
    rowf(12, slot_mode ? C_LYELLOW : C_WHITE, "A%u %s MODE %s  1:SLOT 2:EPX", daddr, b.speed < 3 ? speed[b.speed] : "?",
         slot_mode ? "SLOT" : "EPX");
    const tep_t *in = first_ep(daddr, true);
    if (!in) {
        rowf(13, C_GRAY, "%s", "NO INTERRUPT IN ENDPOINT");
        rowf(14, C_GRAY, "%s", "");
    } else {
        const unsigned sl = in->slot ? slot_of(daddr, in->ep) : 0;
        if (!in->slot) {
            rowf(13, C_WHITE, "IN %02X M%u I%u EPX", in->ep, in->mps, in->interval);
            const uint32_t bc = usbh_dpram->epx_buf_ctrl;
            rowf(14, C_WHITE, "EPX BUF %04lX BS %lu", (unsigned long)(bc & 0xFFFF), (unsigned long)bs_slot[0]);
        } else if (!sl) {
            rowf(13, C_LRED, "IN %02X M%u I%u SLOT GONE", in->ep, in->mps, in->interval);
            rowf(14, C_GRAY, "%s", "");
        } else {
            const uint32_t a = usb_hw->int_ep_addr_ctrl[sl - 1];
            const uint32_t c = usbh_dpram->int_ep_ctrl[sl - 1].ctrl;
            const uint32_t bc = usbh_dpram->int_ep_buffer_ctrl[sl - 1].ctrl;
            rowf(13, C_WHITE, "IN %02X M%u I%u SLOT%u %s A%luE%lu%s IV%lu", in->ep, in->mps, in->interval, sl,
                 usb_hw->int_ep_ctrl >> sl & 1 ? "ON" : "OFF", (unsigned long)(a & USB_ADDR_ENDP1_ADDRESS_BITS),
                 (unsigned long)((a & USB_ADDR_ENDP1_ENDPOINT_BITS) >> USB_ADDR_ENDP1_ENDPOINT_LSB),
                 a & USB_ADDR_ENDP1_INTEP_PREAMBLE_BITS ? "P" : "",
                 (unsigned long)(c >> EP_CTRL_HOST_INTERRUPT_INTERVAL_LSB & 0x3FF));
            rowf(14, C_WHITE, "BUF %04lX %s%s%s L%lu BS %lu", (unsigned long)(bc & 0xFFFF),
                 bc & USB_BUF_CTRL_AVAIL ? "AV " : "", bc & USB_BUF_CTRL_FULL ? "FU " : "",
                 bc & USB_BUF_CTRL_DATA1_PID ? "D1" : "D0", (unsigned long)(bc & USB_BUF_CTRL_LEN_MASK),
                 (unsigned long)bs_slot[sl]);
        }
        rowf(15, in->ok ? C_LGREEN : C_WHITE, "ARM %lu NO %lu CB %lu LAST %s %u", (unsigned long)in->arms,
             (unsigned long)in->refused, (unsigned long)cb, result_name(in->last), in->last_len);
        rowf(16, C_WHITE, "OK %lu %luB STALL %lu FAIL %lu ?%lu", (unsigned long)in->ok, (unsigned long)in->bytes,
             (unsigned long)in->stall, (unsigned long)in->failed, (unsigned long)in->other);
    }
    rowf(17, C_WHITE, "NAK %lu/S TMO %lu/S SEQ %lu ERR %lu", (unsigned long)nak_rate, (unsigned long)tmo_rate,
         (unsigned long)n_seq, (unsigned long)err_ms);
    const tep_t *out = first_ep(daddr, false);
    if (!out) {
        rowf(18, C_GRAY, "%s", "NO INTERRUPT OUT ENDPOINT");
    } else {
        const unsigned sl = out->slot ? slot_of(daddr, out->ep) : 0;
        char where[8];
        if (!out->slot) snprintf(where, sizeof where, "EPX");
        else if (sl) snprintf(where, sizeof where, "SLOT%u", sl);
        else snprintf(where, sizeof where, "NOSLOT");
        rowf(18, C_WHITE, "OUT %02X %s ARM %lu OK %lu F%lu ?%lu", out->ep, where, (unsigned long)out->arms,
             (unsigned long)out->ok, (unsigned long)(out->failed + out->stall), (unsigned long)out->other);
    }
}

static void pad_rows(int n, int r0) {
    cvpad_info_t i;
    if (!cvpad_info(n, &i)) {
        rowf(r0, C_GRAY, "P%d -", n + 1);
        for (int k = 1; k < 6; k++) rowf(r0 + k, C_GRAY, "%s", "");
        return;
    }
    const bool sw = i.driver == CVPAD_SWITCH, xi = i.driver == CVPAD_XINPUT, s2 = i.driver == CVPAD_SWITCH2,
               pt = i.driver == CVPAD_TABLE;
    char stb[8];
    if (pt) {                           // T: and the entry's name: the firmware's table took it
        rowf(r0, i.step == CVPT_STEP_RUN ? C_LGREEN : i.step == CVPT_STEP_GAVE_UP ? C_LRED : C_LYELLOW,
             "P%d T:%s %u.%u %s", n + 1, cvpad_kind(n), i.daddr, i.idx, pt_state(&i, stb, sizeof stb));
    } else if (s2) {
        const bool ready = i.step == SW2PRO_RUN;
        rowf(r0, ready ? C_LGREEN : i.step == SW2PRO_GAVE_UP ? C_LRED : C_LYELLOW, "P%d SW2 %u.%u %.11s T%u R%lu",
             n + 1, i.daddr, i.idx, ready && !i.calibrated ? "READY NOCAL" : sw2pro_step_name(i.step), i.tries,
             (unsigned long)i.restarts);
    } else if (sw) {
        const bool ready = i.step == SWPRO_RUN;
        rowf(r0, ready ? C_LGREEN : C_LYELLOW, "P%d SWITCH %u.%u %.11s T%u R%lu", n + 1, i.daddr, i.idx,
             ready && !i.calibrated ? "READY NOCAL" : swpro_step_name(i.step), i.tries, (unsigned long)i.restarts);
    } else if (xi) {
        rowf(r0, i.states ? C_LGREEN : C_LYELLOW, "P%d %s %u.%u %04X:%04X L%u", n + 1,
             xi_name[i.xtype < 5 ? i.xtype : 0], i.daddr, i.idx, i.vid, i.pid, i.player);
    } else {
        rowf(r0, i.states ? C_LGREEN : C_LYELLOW, "P%d HID %u.%u %04X:%04X D%u%s", n + 1, i.daddr, i.idx, i.vid, i.pid,
             i.desc_len, i.builtin ? " K" : "");
    }
    const uint32_t age = (i.now_us - i.last_us) / 1000;
    rowf(r0 + 1, C_WHITE, "RPT %3lu/S GAP %3luMS AGE %3luMS", (unsigned long)rate[n],
         (unsigned long)MIN(gap_shown[n] / 1000, 999u), (unsigned long)MIN(age, 999u));
    if (pt) {
        const uint8_t *t = cvpt_table();
        rowf(r0 + 2, C_WHITE, "T%u OK:%lu RE:%lu ?:%lu L%u", t ? cvpt_u16(t + 16) : 0, (unsigned long)i.by_id[0],
             (unsigned long)i.by_id[1], (unsigned long)i.by_id[3], i.player);
        char took[12] = "-";              // the start's length, once it is done
        if (i.step == CVPT_STEP_RUN)
            snprintf(took, sizeof took, "%lu.%02luS", (unsigned long)(i.start_us / 1000000),
                     (unsigned long)(i.start_us / 10000 % 100));
        // as a Switch 2 Pro's: [0] the step whose reply last didn't come, [1] replies that didn't come,
        // [2] replies not the step's, [3] vendor transfers failed (cvpad.h)
        if (i.result[1])
            rowf(r0 + 3, C_LYELLOW, "ST %s O%lu NR%u S%u T%u R%lu", took, (unsigned long)MIN(i.sent, 999u), i.result[1],
                 i.result[0] + 1, i.tries, (unsigned long)i.restarts);
        else
            rowf(r0 + 3, C_WHITE, "ST %s O%lu E%u B%lu ?%u R%lu", took, (unsigned long)MIN(i.sent, 999u), i.result[3],
                 (unsigned long)MIN(i.send_busy, 99999u), i.result[2], (unsigned long)i.restarts);
    } else if (s2) {
        rowf(r0 + 2, C_WHITE, "09:%lu RE:%lu ?:%lu L%u", (unsigned long)i.by_id[0], (unsigned long)i.by_id[1],
             (unsigned long)i.by_id[3], i.player);
        char took[12] = "-";              // the start's length, once it is done
        if (i.step == SW2PRO_RUN)
            snprintf(took, sizeof took, "%lu.%02luS", (unsigned long)(i.start_us / 1000000),
                     (unsigned long)(i.start_us / 10000 % 100));
        // result: [0] the step whose reply last didn't come, [1] replies that didn't come,
        // [2] replies not the step's, [3] bulk transfers failed (cvpad.h)
        if (i.result[1])
            rowf(r0 + 3, C_LYELLOW, "ST %s O%lu NR%u %.11s", took, (unsigned long)MIN(i.sent, 999u), i.result[1],
                 sw2pro_step_name(i.result[0]));
        else
            rowf(r0 + 3, C_WHITE, "ST %s O%lu E%u B%lu ?%u", took, (unsigned long)MIN(i.sent, 999u), i.result[3],
                 (unsigned long)MIN(i.send_busy, 99999u), i.result[2]);
    } else if (sw) {
        rowf(r0 + 2, C_WHITE, "30:%lu 21:%lu 81:%lu ?:%lu", (unsigned long)i.by_id[0], (unsigned long)i.by_id[1],
             (unsigned long)i.by_id[2], (unsigned long)i.by_id[3]);
        char st[9];
        for (int k = 0; k < 8; k++) {
            const uint8_t v = i.result[k];
            st[k] = v & SWPRO_SKIPPED ? 'X' : !v && k >= i.step ? '.' : (char)('0' + MIN(v & 0x7F, 9));
        }
        st[8] = 0;
        char took[12] = "-";              // the start's length, once it is done
        if (i.step == SWPRO_RUN)
            snprintf(took, sizeof took, "%lu.%02luS", (unsigned long)(i.start_us / 1000000),
                     (unsigned long)(i.start_us / 10000 % 100));
        rowf(r0 + 3, C_WHITE, "ST %s %s E%lu F%lu B%lu", st, took, (unsigned long)i.empty,
             (unsigned long)i.rearm_failed, (unsigned long)MIN(i.send_busy, 99999u));
    } else if (xi) {
        rowf(r0 + 2, C_WHITE, "OK:%lu PR:%lu GIP:%lu ?:%lu", (unsigned long)i.by_id[0], (unsigned long)i.by_id[1],
             (unsigned long)i.by_id[2], (unsigned long)i.by_id[3]);
        static const char *const step[] = {"ASK", "POWER", "S INIT", "EXTRA", "PDP LED", "PDP AUTH", "RUN"};
        rowf(r0 + 3, C_WHITE, "%s O%lu B%lu R%lu X%lu S%lu F%lu", i.step <= XI_STEP_RUN ? step[i.step] : "?",
             (unsigned long)MIN(i.sent, 999u), (unsigned long)MIN(i.send_busy, 999u), (unsigned long)i.restarts,
             (unsigned long)i.failed, (unsigned long)i.stalls, (unsigned long)i.rearm_failed);
    } else {
        rowf(r0 + 2, C_WHITE, "OK:%lu ?:%lu C%04X", (unsigned long)i.by_id[0], (unsigned long)i.by_id[3], i.desc_crc);
        rowf(r0 + 3, C_WHITE, "E%lu F%lu X%lu S%lu", (unsigned long)i.empty, (unsigned long)i.rearm_failed,
             (unsigned long)i.failed, (unsigned long)i.stalls);
    }
    char hex[33], *o = hex;
    o += sprintf(o, "%02X:", i.raw_len);
    for (int k = 0; k < 14 && k < i.raw_len; k++) o += sprintf(o, "%02X", i.raw[k]);
    rowf(r0 + 4, C_CYAN, "%s", i.raw_len ? hex : "NO REPORT YET");
    static const char *const name[GP_BUTTONS] = {"UP", "DN", "LT", "RT", "B", "A", "Y", "X", "L", "R", "ZL", "ZR",
                                                 "-", "+", "HOME", "CAP", "LS", "RS"};
    char b[64] = "BTN";
    o = b + 3;
    for (int k = 0; k < GP_BUTTONS; k++)
        if (i.pad.buttons >> k & 1) o += sprintf(o, " %s", name[k]);
    // a Switch 2 Pro's buttons that gamepad.h has no place for (games don't get them)
    if (i.extra & SW2PRO_X_C) o += sprintf(o, " C");
    if (i.extra & SW2PRO_X_GL) o += sprintf(o, " GL");
    if (i.extra & SW2PRO_X_GR) o += sprintf(o, " GR");
    if (!i.live) rowf(r0 + 5, C_GRAY, "%s", "NO STATE READ YET");
    else if (!i.states && !i.pad.buttons) rowf(r0 + 5, C_GRAY, "%s", "AT REST TILL IT SENDS ONE");
    else if (i.pad.buttons || i.extra) rowf(r0 + 5, C_LYELLOW, "%s", b);
    else rowf(r0 + 5, C_GRAY, "STK %5d %5d %5d %5d", i.pad.lx, i.pad.ly, i.pad.rx, i.pad.ry);
}

static void rows(uint32_t t) {
    if (t - rate_at >= 1000000) {
        rate_at = t;
        for (int n = 0; n < CVPAD_MAX; n++) {
            cvpad_info_t i;
            if (cvpad_info(n, &i)) {
                rate[n] = i.reports - rate_last[n];
                rate_last[n] = i.reports;
                gap_shown[n] = i.gap_max_us;
                cvpad_info_lap(n);
            } else {
                rate[n] = rate_last[n] = gap_shown[n] = 0;
            }
        }
        const uint32_t nk = nak_ms, tm = n_tmo;
        nak_rate = nk - nak_last;
        nak_last = nk;
        tmo_rate = tm - tmo_last;
        tmo_last = tm;
        const uint32_t irq = save_and_disable_interrupts();
        const uint32_t in = irq_n, ic = irq_cyc, im = irq_max;
        irq_max = 0;
        restore_interrupts(irq);
        const uint32_t mhz = clock_get_hz(clk_sys) / 1000000u;
        irq_us_s = in == irq_n_last ? 0 : (ic - irq_cyc_last) / mhz;
        irq_max_us = (im + mhz - 1) / mhz;
        irq_n_last = in;
        irq_cyc_last = ic;
    }
    const uint32_t us = cvpad_task_max_us();
#if TUSB_VERSION_NUMBER >= 2100
    char title[33];
    snprintf(title, sizeof title, "PAD TEST IRQ %lu.%luUS/MS M%lu", (unsigned long)(irq_us_s / 1000),
             (unsigned long)(irq_us_s / 100 % 10), (unsigned long)irq_max_us);
    const int w = 31 - (int)strlen(title);
    rowf(0, C_LRED, "%s%*luS", title, w > 1 ? w : 1, (unsigned long)(t / 1000000));
#else
    rowf(0, C_LRED, "PAD TEST TINYUSB %-6s %6luS", PADDIAG_TUSB, (unsigned long)(t / 1000000));
#endif
    rowf(1, C_WHITE, "ATT %lu REM %lu EP %lu CH %lu %lu.%02luMS", (unsigned long)n_attach, (unsigned long)n_remove,
         (unsigned long)n_hub_ep, (unsigned long)n_hub_change, (unsigned long)(us / 1000), (unsigned long)(us / 10 % 100));
    const uint32_t irq0 = save_and_disable_interrupts();
    const udev_t d = devs[0];
    restore_interrupts(irq0);
    if (!d.daddr) {
        rowf(2, C_GRAY, "%s", "NO DEVICE BUT HUBS");
        rowf(3, C_GRAY, "%s", "");
        rowf(4, C_GRAY, "%s", "");
    } else {
        if (d.have) rowf(2, C_LBLUE, "A%u %04X:%04X %uIF L%u", d.daddr, d.vid, d.pid, d.nif, d.total);
        else rowf(2, C_LBLUE, "A%u %04X:%04X", d.daddr, d.vid, d.pid);
        rowf(3, C_LBLUE, "%s", d.ifs[0]);
        rowf(4, C_LBLUE, "%s", d.ifs[1]);
    }
    // the device the transfer rows follow: pad 1's, or the newest
    cvpad_info_t p1;
    const bool have_p1 = cvpad_info(0, &p1);
    const uint8_t ud = have_p1 ? p1.daddr : d.daddr;
    tuh_bus_info_t b = {0};
    if (ud) tuh_bus_info_get(ud, &b);
    const unsigned h = (unsigned)(b.hub_addr - 1 - CFG_TUH_DEVICE_MAX);
    if (ud && b.hub_addr && h < CFG_TUH_HUB && b.hub_port < 16) {
        const hport_t hp = hports[h][b.hub_port];
        rowf(5, C_LBLUE, "HUB A%u P%u %04X %04X #%lu R%lu L%lu", b.hub_addr, b.hub_port, hp.status, hp.change,
             (unsigned long)hp.polls, (unsigned long)n_replug, (unsigned long)n_left);
    } else {
        rowf(5, n_left ? C_LRED : C_GRAY, "HUB - R%lu L%lu", (unsigned long)n_replug, (unsigned long)n_left);
    }
    pad_rows(0, 6);
    usb_rows(ud, have_p1 ? p1.reports + p1.failed : 0);
    pad_line(1, 19);
    const uint32_t irq = save_and_disable_interrupts();
    const uint32_t n = log_n;
    for (int k = 0; k < LOGN; k++) {
        const uint32_t at = n + (uint32_t)k;            // oldest first
        const char *l = n >= LOGN ? logs[at % LOGN] : (uint32_t)k < n ? logs[k] : "";
        snprintf(row[20 + k], sizeof row[0], "%s", l);
        colour[20 + k] = C_GRAY;
    }
    restore_interrupts(irq);
}

static void draw(canvas_t *c, bool all, void *ctx) {
    (void)ctx;
    for (int r = 0; r < ROWS; r++) {
        if (!all && colour[r] == shown_colour[r] && !strcmp(row[r], shown[r])) continue;
        cvs_line(c, 0, r * 8, VDP_W, row[r], colour[r] ? colour[r] : C_GRAY, C_BLACK, 1);
        memcpy(shown[r], row[r], sizeof shown[r]);
        shown_colour[r] = colour[r];
    }
}

// the keypad (the kernel's KEY reports: its 4 lines, low = pressed), taken once two agree: 1 polls a pad's
// interrupt IN endpoint by the controller's poller (MODE SLOT, to compare), 2 on EPX as the driver does; either
// replugs the pads so it takes effect, and tries again any port hub.c gave up on
static void key_report(uint8_t bits) {
    static uint8_t raw = 0xFF, held = 0xFF;
    static const int8_t key[16] = {-1, 8, 4, 5, -1, 7, 11, 2, -1, 10, 0, 9, 3, 1, 6, -1};   // (cvinput.h's)
    const uint8_t v = bits & 0x0F;
    if (v != raw) {
        raw = v;
        return;
    }
    if (v == held) return;
    held = v;
    if (key[v] == 1) set_mode(true);
    else if (key[v] == 2) set_mode(false);
}

// one pass of the loop: the console (power, RESET, the kernel's reports), the screen
static void pass(bool usb) {
    static uint32_t t_ui;
    const uint32_t t = time_us_32();
    cvk_task(t);
    if (usb) cvpad_task();              // (TinyUSB 0.18: no timer)
    int k;
    uint8_t bits;
    while (cvk_report(t, &k, &bits))
        if (k == REPORT_KIND_ACK || k == REPORT_KIND_HELLO) cvs_report(&scr, k == REPORT_KIND_HELLO, bits & 31, t);
        else if (k == REPORT_KIND_KEY && usb) key_report(bits);
    if (t - t_ui >= UI_US) {
        t_ui = t;
        rows(t);
        const size_t n = cvs_update(&scr, draw, NULL, list, sizeof list, t);
        if (n) cvk_list(list, n, scr.out_full, scr.seq);
    }
}

// panic() (CMakeLists.txt: PICO_PANIC_FUNCTION), TinyUSB's host driver's
// among them: its message as the log's last line, and the screen kept up
// from here (wherever here is: an interrupt too), USB stopped. RESET still
// goes back to the menu.
void __attribute__((noreturn)) paddiag_panic(const char *fmt, ...) {
    char b[64] = "PANIC ";
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b + 6, sizeof b - 6, fmt, ap);
    va_end(ap);
    for (char *c = b; *c; c++)
        if (*c == '\n') *c = ' ';
    save_and_disable_interrupts();
    log_line(b);
    cvk_note("Pad Test: panic");
    for (;;) pass(false);
}

int main(void) {
    static const cvk_config_t cfg = {rom_image, addr_line, data_bit, handoff_bin, HANDOFF_BIN_LEN};
    cvk_start(&cfg);
    cvs_init(&scr);
    cvk_note("Pad Test");
    cvpad_set_log(log_line);
    cvpad_set_tick(tick);
    log_line("RESET: BACK TO THE MENU");
    m33_hw->demcr |= M33_DEMCR_TRCENA_BITS;             // the cycle counter, for the USB interrupt's time
    m33_hw->dwt_ctrl |= M33_DWT_CTRL_CYCCNTENA_BITS;
    cvpad_init();
    // after TinyUSB's own handler (hcd_init() adds it, first in order), on this core, as TinyUSB's is
    irq_add_shared_handler(USBCTRL_IRQ, irq_end, PICO_SHARED_IRQ_HANDLER_LOWEST_ORDER_PRIORITY);
    for (;;) pass(true);
}
