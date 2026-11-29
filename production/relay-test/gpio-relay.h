/**
 * @brief Interface to relays driven directly by GPIO pins (ACME signal)
 */
#ifndef __GPIO_RELAY__H__
#define __GPIO_RELAY__H__
#include <string>

#include "relay.h"

/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/

/**
 * @brief Relays driven directly by GPIO pins
 */
namespace GpioRelay {
/**
 * @brief Return the status of a relay
 * @param relay_number The relay to check
 * @return The relay status
 */
extern std::string RelayStatus(const unsigned int relay_number);
extern void Relay(
	const char* const ThreadName,	// Name of the thread doing the change
	const char* const RelayName, // The name of the relay
	const RELAY_STATE state	// The state of the relay
);
extern void RelayReset(void);
/// Set up the relays (same as RelayReset())
inline void RelaySetup(void) { RelayReset();}
extern bool Verbose;	///< Do we chatter
extern bool Simulate;	///< Simulate relay information
}
#endif // __GPIO_RELAY__H__
