/**
 * @brief Shared memory status block for garden, relay-test and acme
 *
 * The running program (garden, relay-test or acme) creates a POSIX
 * shared memory object named STATUS_NAME and keeps it up to date.
 * The status program maps it read only and prints it.
 *
 * Only one of these programs ever runs at a time, so they all use the
 * same name.  The layout depends on the RELAY_xxx define the program
 * was compiled with, so the status program must be built with the same
 * define as the program it is reading.  StatusOpen() checks the size
 * of the object to catch a mismatch.
 *
 * Who updates what:
 * - RelayStatus  -- relay.cpp (SetRelay()), once given the pointer by
 * 		     RelayStatusInit()
 * - SwitchStatus -- garden.cpp (RELAY_GARDEN only)
 * - ButtonLog    -- garden.cpp (RELAY_GARDEN only), newest entry first
 */
#ifndef __STATUS_H__
#define __STATUS_H__

#include <time.h>

#if defined(RELAY_GARDEN) && !defined(RELAY_TEST)
#define STATUS_EXTENDED
#else // defined(RELAY_GARDEN) && !defined(RELAY_TEST)
#undef STATUS_EXTENDED
#endif // defined(RELAY_GARDEN) && !defined(RELAY_TEST)
       
#ifdef STATUS_EXTENDED
    static const unsigned int STATUS_MAGIC = 0x11112222; 	// Magic number in the shared memory segment
#else // STATUS_EXTENDED
    static const unsigned int STATUS_MAGIC = 0xeeeeffff; 	// Magic number in the shared memory segment
#endif // RELAY_GARDEN (RELAY_ACME)

#include "relay.h"
#ifdef RELAY_GARDEN
#include "gpio.h"
#endif // RELAY_GARDEN

/// Name of the shared memory object (appears as /dev/shm/status)
static const char* const STATUS_NAME = "/status";

/// Number of relays in the RelayStatus array
static const unsigned int RELAY_COUNT = static_cast<unsigned int>(RELAY_NAME::LAST_RELAY) + 1;

/// Status of a single relay
struct RelayStatus {
    RELAY_STATE State;		///< State of the relay
};

#ifdef STATUS_EXTENDED
/// Input switches
enum class SWITCHES {SILENT};
#define LAST_SWITCH SWITCHES::SILENT	///< Last switch in the list

/// Number of switches in the SwitchStatus array
static const unsigned int SWITCH_COUNT = static_cast<unsigned int>(LAST_SWITCH) + 1;

/// Status of a single input switch
struct SwitchStatus {
    GPIO_STATE Status;		///< Current reading of the switch
};

/// Number of entries in the button log
static const unsigned int BUTTON_LOG_SIZE = 10;

/// One entry in the button log
struct ButtonLog {
    char Button;		///< Button that was pressed
    time_t When;		///< When it was pressed (0 = unused entry)
};
#endif // STATUS_EXTENDED

/// The whole shared memory block
struct SharedStatus {
    /// Magic number for this type of block
    unsigned int Magic;
    /// Status of each relay indexed by relay number
    struct RelayStatus RelayStatus[RELAY_COUNT];
#ifdef STATUS_EXTENDED
    /// Status of each input switch indexed by switch
    struct SwitchStatus SwitchStatus[SWITCH_COUNT];
    /// Last few button presses, newest first
    struct ButtonLog ButtonLog[BUTTON_LOG_SIZE];
#endif // STATUS_EXTENDED
};

/**
 * @brief Create (or re-create) the shared status memory, zeroed
 *
 * Failure is not fatal: a message is sent to syslog and nullptr is
 * returned so the program can run without a status block.
 *
 * @return Pointer to the shared memory or nullptr on error
 */
extern struct SharedStatus* StatusCreate(void);

#endif // __STATUS_H__
