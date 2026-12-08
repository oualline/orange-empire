/**
 * @brief Device and pipe names used by the garden programs
 */
#ifndef __DEVICE_H__
#define __DEVICE_H__

/// Device name of the wireless keypad
static const char* const KEYPAD = 
    "/dev/input/by-id/usb-G-Tech_CHINA_USB_Wireless_Mouse___Keypad_V1.02-event-kbd";

/// Device name of the prokey 55 reader
static const char* const PROKEY55 = 
    "/dev/input/by-id/usb-PoLabs_PoKeys56U_2.34126-if02-event-kbd";

/// Socket from input handler to garden
static const char* const INPUT_PIPE = "/tmp/garden.input";

/// Device name of the Teensy (AVR) keyboard
static const char* const AVR_KBD = "/dev/input/by-id/usb-MfgName_Keyboard-event-kbd";

/**
 * @brief GPIO line for the silent switch (physical pin 16)
 *
 * The switch shorts the pin to ground when silent is on.  Open it with
 * OpenInput(true, true) (pull-up, active low) so Get() returns GPIO_ON
 * when silent is on.
 *
 * @note This is the BCM GPIO number, not the wiringPi pin number.
 */
static const char* const SILENT_SWITCH = "GPIO23";

#endif // __DEVICE_H__
