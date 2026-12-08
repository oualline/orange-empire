#ifndef __GPIO_LIST_H_
#define __GPIO_LIST_H_
/**
 * Common definitions for gpio-input
 *
 * #define GEN_INFO Generate GpioInfo structure
 * #define GEN_PIN  Generate InputPins structure
 */

/**
 * Generate various data structures associated with the 
 * GPIO input.
 *
 * D(ENUM, NAME, Pin number, Description)
 */
#define GPIO_LIST \
	D(SILENT_SWITCH, "GPIO21", 40, "Silent Switch"),

#define D(E, N, P, T) E
enum class GPIO_ENUM {
	GPIO_LIST
};
#undef D

#ifdef GEN_PIN
/**
 * Define the actual pins used for this device
 */
#define D(E, N, P, T) GpioPin(N)
static GpioPin InputPins[] = {
	GPIO_LIST
};
#undef D
/**
 * Turn enum into an index
 *
 * @param eValue Value of the enum
 *
 * @returns Index into the array
 */
static inline unsigned int gIndex(const GPIO_ENUM eValue) {
    return(static_cast<unsigned int>(eValue));
}
/**
 * Turn enum into pin class
 *
 * @param eValue Value of the enum
 *
 * @returns Index into the array
 */
GpioPin& GPin(const GPIO_ENUM eValue) {
    return(InputPins[gIndex(eValue)]);
}
#endif // GEN_PIN

#ifdef GEN_INFO
/**
 * Define a general informaiton structure for 
 * each GPIO pin.
 */
#define D(E, N, P, T) {N, P, T}
static struct GpioInfo {
    const char* const PinName;	// Name of the gpio pin
    const unsigned int Physical;// Physical pin
    const char* const Name;	// Name of the device
} GpioInfo[] = {
	GPIO_LIST
};
#undef D

/**
 * Given a enum, return info
 *
 * @param eValue Pin enum
 *
 * @returns Info structure
 */
static const struct GpioInfo& GInfo(const GPIO_ENUM eValue) {
	return(GpioInfo[static_cast<unsigned int>(eValue)]);
}
#endif // GEN_INFO

#endif // __GPIO_LIST_H_
