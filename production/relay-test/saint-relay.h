#ifndef __SAINT_RELAY_H__
#define __SAINT_RELAY_H__

#include <libftdi1/ftdi.h>

enum class RELAY_STATE;	// State of the relay

/**
 * The driver for the ftdi device
 */
class Ftdi {
    private:
	bool Simulate;	// Do not do the work
	bool Verbose;	// Chatter
	///< The fdti context we are using
	struct ftdi_context* ftdi = nullptr;

	const unsigned int Index;	// Device index
    public:
	unsigned char RelayBits = 0;		// The bits we have the relay set to
    public:
	explicit Ftdi(const bool _Simulate, const bool _Verbose, const unsigned int _Index):
	    Simulate(_Simulate), Verbose(_Verbose), Index(_Index) {}
	Ftdi(const Ftdi&) = delete;
	Ftdi(Ftdi&&) = delete;
	Ftdi& operator =(const Ftdi&) = delete;
	Ftdi& operator =(Ftdi&&) = delete;
	~Ftdi() {
	    if (ftdi != nullptr) {
		ftdi_free(ftdi);
		ftdi=nullptr;
	    }
	}
    public:
	/**
	 * Initialize the device 
	 */
	void Init();
	/**
	 * Open or reopen the device.
	 */
	void OpenDevice();
	/**
	 * Close the device
	 */
	void CloseDevice();
	/**
	 * Write relay data to device
	 */
	void WriteRelayBits();
};

class Saint {
    public:
	bool Simulate = false;	// Simlate result
	bool Verbose = false;	// Verbose output
	const unsigned int Index; // Index for the device
	Ftdi FtdiInterface;	// Physical interface
    public:
	explicit Saint(const unsigned int _Index):Index(_Index),FtdiInterface(Simulate, Verbose, _Index) {}
	Saint(const Saint&) = delete;
	Saint(Saint&&) = delete;
	Saint& operator = (const Saint&) = delete;
	Saint& operator = (Saint&&) = delete;
	~Saint() = default;
    public:
	void Init();	
	void SetRelay(const char* const ThreadName, 
		const unsigned int Relay, 
		const RELAY_STATE What);
};
extern void Saint1Relay(const char* const ThreadName, const unsigned int ModuleId, const RELAY_STATE State);
extern void Saint2Relay(const char* const ThreadName, const unsigned int ModuleId, const RELAY_STATE State);
#endif // __SAINT_RELAY_H__
