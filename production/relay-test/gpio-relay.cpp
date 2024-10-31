#undef RELAY_DEBUG
#include <string>
#include <iostream>
#include <sstream>

#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <string.h> // needed for memset
#include <poll.h>
#include <syslog.h>
#include <pthread.h>
#include <wiringPi.h>

#include "relay.h"
 
namespace GpioRelay {

bool Simulate = false;	// Do not really do the work
bool Verbose = false;	// Chatter?

#undef GPIO
#define GPIO(x) x
#define D(a,b,c,d) d
// A list of all the relay pins
static int RelayPins[] = {
    RELAY_LIST
    -1
};
#undef D
/*
 * Reset all the relays and initalize the system
 */
void RelayReset(void)
{
    if (wiringPiSetup() != 0) 
	throw(RelayError("Unable to setup GPIO relays"));

    syslog(LOG_INFO, "Reset all relays");
    for (unsigned int i = 0; RelayPins[i] >= 0; ++i) {
	pinMode(RelayPins[i], OUTPUT);
	digitalWrite(RelayPins[i], LOW);
    }
}

/*
 * Set the state of a relay
 *
 * @param ThreadName Name of who's turning on the relay
 * @param RelayNumber  The name of the relay
 * @param state The state we want to set the relay to
 *
 * @throws RelayError If an error occurs
 */
void Relay(
	const char* const ThreadName,	// Name of the thread doing the change
	const unsigned int RelayNumber, // The name of the relay
	const enum RELAY_STATE state	// The state of the relay
) {

    if (Verbose) {
	syslog(LOG_INFO, "THREAD: %s RELAY %d: STATE: %s",
	    ThreadName, RelayNumber,
	    (state == RELAY_STATE::RELAY_ON ? "On" : "Off"));
    }
    if (!Simulate)
	digitalWrite(RelayNumber, state == RELAY_STATE::RELAY_ON ? HIGH : LOW);
}

} // Namespace
