#ifndef _TUSB_CONFIG_H_
#define _TUSB_CONFIG_H_

// Configure TinyUSB for Device Mode
#define CFG_TUSB_RHPORT0_MODE   OPT_MODE_DEVICE
#define CFG_TUD_ENDPOINT0_SIZE  64

// Enable 1 HID interface
#define CFG_TUD_HID             1

// HID endpoint buffer size
#define CFG_TUD_HID_EP_BUFSIZE  16

#endif /* _TUSB_CONFIG_H_ */