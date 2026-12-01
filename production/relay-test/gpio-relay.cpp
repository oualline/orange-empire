/**
 * @brief Relays driven directly by Raspberry Pi GPIO pins (ACME signal)
 */
#undef RELAY_DEBUG
#include <string>
#include <iostream>
#include <sstream>
#include <vector>
#include <memory>

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h> // needed for memset
#include <poll.h>
#include <syslog.h>
#include <pthread.h>

#include "relay.h"
#include "gpio.h"
 
namespace GpioRelay {

bool Simulate = false;	///< Do not really do the work
bool Verbose = false;	///< Chatter?
			//
#define D(a,b,c,d, e) GpioPin(e)	///< Turn RELAY_LIST into GPIO pins
/// A list of all the relay pins
static GpioPin RelayPins[] = {
    RELAY_LIST
};
#undef D

/**
 * @brief Reset all the relays and initalize the system
 */
void RelayReset(void)
{
    syslog(LOG_INFO, "Reset all relays");
    for (unsigned int i = 0; i <= static_cast<unsigned int>(RELAY_NAME::LAST_RELAY); ++i) {
	// Only request the line the first time; later resets just turn it off
	if (!RelayPins[i].IsOpen())
	    RelayPins[i].OpenOutput(false);
	else
	    RelayPins[i].Set(false);
    }
}

/**
 * @brief Set the state of a relay
 *
 * @param ThreadName Name of who's turning on the relay
 * @param RelayNumber The GPIO pin name of the relay
 * @param state The state we want to set the relay to
 *
 * @throws RelayError If an error occurs
 */
void Relay(
	const char* const ThreadName,	// Name of the thread doing the change
	const char* const RelayNumber,  // The name of the relay
	const RELAY_STATE state		// The state of the relay
) {

    if (Verbose) {
	syslog(LOG_INFO, "THREAD: %s RELAY %s: STATE: %s",
	    ThreadName, RelayNumber,
	    (state == RELAY_STATE::RELAY_ON ? "On" : "Off"));
    }
    if (!Simulate) {
	for (auto& APin: RelayPins) {
	    if (strcmp(RelayNumber, APin.GpioPinName) == 0) {
		APin.Set(state == RELAY_STATE::RELAY_ON);
		break;
	    }
	}
    }
}

} // Namespace
