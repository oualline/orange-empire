/**
 * @brief Relay information table and the relay module instances
 */
#ifdef RELAY_ACME
#include "gpio-relay.h"
#endif // RELAY_ACME
#include "relay.h"

/// Information about each relay, generated from RELAY_LIST
struct RelayInfoStruct RelayInfo[] = {
#define D(P1, P2, P3, P4, P5) {P2, P3, P4, P5}	// Build a RelayInfoStruct from RELAY_LIST
    RELAY_LIST
#undef D
    {nullptr, '\0', nullptr, RELAY_NONE}
};

#ifndef RELAY_ACME
Saint Saint1(1);	///< First saint relay
Saint Saint2(0);	///< Second saint relay
#endif // RELAY_ACME


