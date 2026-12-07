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



#include "status.h"

/// Where we record the relay states (nullptr = nowhere)
static struct RelayStatus* RelayStatusArray = nullptr;

/**
 * @brief Tell the relay module where to record relay states
 *
 * All relays are marked off.
 *
 * @param Status The RelayStatus array in shared memory (nullptr = don't record)
 */
void RelayStatusInit(struct RelayStatus* const Status)
{
    RelayStatusArray = Status;
    RelayStatusReset();
}

/**
 * @brief Mark relays off in the status array after a reset
 *
 * @param Which Only mark the relays driven by this function (nullptr = all)
 */
void RelayStatusReset(RelayFunct* const Which)
{
    if (RelayStatusArray == nullptr)
	return;
    for (unsigned int i = 0; i < RELAY_COUNT; ++i) {
	if ((Which == nullptr) || (RelayInfo[i].FunctPtr == Which))
	    RelayStatusArray[i].State = RELAY_STATE::RELAY_OFF;
    }
}

/**
 * @brief Turn a relay on or off and record the new state
 *
 * The state is only recorded if the relay function did not throw.
 *
 * @param ThreadName Name of who is doing this
 * @param Relay The relay to change
 * @param State The state to change it to
 */
void SetRelay(const char* const ThreadName, const RELAY_NAME Relay, const RELAY_STATE State)
{
    // Index as an unsigned
    const unsigned int Index = static_cast<unsigned int>(Relay);
    RelayInfo[Index].FunctPtr(ThreadName, RelayInfo[Index].ModuleId, State);
    if (RelayStatusArray != nullptr)
	RelayStatusArray[Index].State = State;
}
