/**
 * @brief Interface to the original Numato 16 channel USB relay board
 */
#ifndef __ORIG_RELAY__H__
#define __ORIG_RELAY__H__
#include <string>

/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/

/**
 * @brief Driver for the original Numato 16 channel USB relay board
 */
namespace OrigRelay {
extern void RelaySetup(void);
extern std::string RelayStatus(const unsigned int RelayNumber);
extern void Relay(
	const char* const ThreadName,	// Name of the thread doing the change
	const unsigned int RelayNumber, // The number of the relay
	const enum RELAY_STATE state	// The state of the relay
);
extern void RelayReset(void);
extern bool Verbose;	///< Do we chatter
extern bool Simulate;	///< Simulate relay information
}
#endif // __ORIG_RELAY__H__
