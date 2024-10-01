#ifndef __SAINT_RELAY_H__
#define __SAINT_RELAY_H__

#include <libftdi1/ftdi.h>

enum class RELAY_STATE;	// State of the relay

class Saint {
    public:
	bool Simulate = false;	///< Simlate result
	bool Verbose = false;	///< Verbose output
	///< The fdti context we are using
	struct ftdi_context* ftdi = nullptr;
	unsigned char RelayBits = 0;		///< The bits we have the relay set to
    public:
	Saint() = default;
	Saint(const Saint&) = delete;
	Saint(Saint&&) = delete;
	Saint& operator = (const Saint&) = delete;
	Saint& operator = (Saint&&) = delete;
	~Saint() = default;
    public:
	void Init(const unsigned int index);	//@todo constructor instead  
	void SetRelay(const char* const ThreadName, 
		const unsigned int Relay, 
		const RELAY_STATE What);
};
#endif // __SAINT_RELAY_H__
