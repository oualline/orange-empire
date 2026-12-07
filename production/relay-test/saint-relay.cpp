/**
 * @brief Driver for the FTDI based "Saint" 8 channel relay modules
 */
#include <iostream>

#include <stdlib.h>
#include <unistd.h>
#include <syslog.h>

#include "relay.h"

/**
 * @brief Initialize the relay controller.
 * Turn everything off.
 */
void Saint::Init()
{
    FtdiInterface.Init(Simulate);
}

/**
 * @brief Set a relay to the given state
 *
 * @param ThreadName Who's calling
 * @param Relay The relay (1-8) to set
 * @param What Set it on or off
 */
void Saint::SetRelay(const char* const ThreadName, const unsigned int Relay, const RELAY_STATE What)
{
    if (Verbose) {
	syslog(LOG_INFO, "THREAD: %s RELAY %u: STATE: %s",
	    ThreadName, Relay,
	    (What == RELAY_STATE::RELAY_ON ? "On" : "Off"));
    }
    if (Simulate)
	return;
    switch (What) {
	case RELAY_STATE::RELAY_ON:
	    FtdiInterface.RelayBits |= (1 << (Relay-1));
	    break;
	case RELAY_STATE::RELAY_OFF:
	    FtdiInterface.RelayBits &= ~(1 << (Relay-1));
	    break;
	default:
	    std::cerr << "ERROR: Impossible on/off value" << std::endl;
	    exit(8);
    }
    FtdiInterface.WriteRelayBits();
}

void Ftdi::Init(const bool _Simulate)
{
    Simulate = _Simulate;
    // Start with everything off
    RelayBits = 0;
    OpenDevice();
}
void Ftdi::OpenDevice()
{
    if (Simulate)
	return;

    if ((ftdi = ftdi_new()) == 0)
    {
	std::cout << "ftdi_new failed" << std::endl;
	exit(8);
    }

    // These are the vender and product numbers of the device
    int result = ftdi_usb_open_desc_index(ftdi, 0x0403, 0x6001, nullptr, nullptr, Index);

    if (result != 0)
    {
	std::cerr << "Error: Unable to open ftdi device: " << result << 
	    "(" << ftdi_get_error_string(ftdi) << ')' << std::endl;
	exit(8);
    }
    ftdi_set_bitmode(ftdi, 0xFF, BITMODE_BITBANG);

    result = ftdi_write_data(ftdi, &RelayBits, 1);
    if (result != 1) {
	throw(RelayError("ERROR: Unable to write to relay device"));
    }
}

void Ftdi::CloseDevice()
{
    if (ftdi != nullptr) {
	ftdi_free(ftdi);
	ftdi = nullptr;
    }
}

void Ftdi::WriteRelayBits()
{
    static const unsigned int MAX_TRIES = 3;	// Try to get interface to work

    for (unsigned int Try = 0; Try < MAX_TRIES; ++Try) {
	// Write data get result
	ssize_t result = ftdi_write_data(ftdi, &RelayBits, 1);
	if (result == 1) 
	    return;
	sleep(3);
	CloseDevice();
	OpenDevice();
    }
    throw(RelayError("ERROR: Unable to write to relay device"));
}
/**
 * @brief Turn on or or a Saint relay / module 1
 *
 * @param ThreadName Name of the thread doing the work
 * @param ModuleId The relay id for this module
 * @param State State to set
 */
void Saint1Relay(const char* const ThreadName, const unsigned int ModuleId, const RELAY_STATE State)
{
    Saint1.SetRelay(ThreadName, ModuleId, State);
}
/**
 * @brief Turn on or or a Saint relay / module 2
 *
 * @param ThreadName Name of the thread doing the work
 * @param ModuleId The relay id for this module
 * @param State State to set
 */
void Saint2Relay(const char* const ThreadName, const unsigned int ModuleId, const RELAY_STATE State)
{
    Saint2.SetRelay(ThreadName, ModuleId, State);
}
