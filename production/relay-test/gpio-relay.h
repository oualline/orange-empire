#ifndef __GPIO_RELAY__H__
#define __GPIO_RELAY__H__
#include <string>

#include "relay.h"

/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/

namespace GpioRelay {
extern std::string RelayStatus(const unsigned int relay_number);
extern void Relay(
	const char* const ThreadName,	// Name of the thread doing the change
	const unsigned int RelayName, // The name of the relay
	const enum RELAY_STATE state	// The state of the relay
);
extern void RelayReset(void);
inline void RelaySetup(void) { RelayReset();}
extern bool Verbose;	// Do we chatter
extern bool Simulate;	// Simulate relay information
}
#endif // __GPIO_RELAY__H__
