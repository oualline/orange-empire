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

#include "relay.h"
 
namespace OrigRelay {

bool Simulate = false;	// Do not really do the work
bool Verbose = false;	// Chatter?
/*
 * Due to the linux kernel changing the low leval naming conventions and
 * Numato labs improving their firmware, the name of the actual device
 * changes.  We're going to try the following in order to figure out 
 * which one is actually connected.
 */
#define RELAY_DEVICE1 "/dev/serial/by-id/usb-Microchip_Technology_Inc._CDC_RS-232_Emulation_Demo-if00"
#define RELAY_DEVICE2 "/dev/serial/by-id/usb-Numato_Systems_Pvt._Ltd._Numato_Lab_16_Channel_USB_Relay_Module-if00"
#define RELAY_DEVICE3 "/dev/serial/by-id/usb-Numato_Systems_Pvt._Ltd._Numato_Lab_2_Channel_USB_Powered_Relay_Module-if00"
static int relay_fd = -1;	// FD of the serial connection to the realy

// Mutex so we do access one operation at a time
static pthread_mutex_t relay_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * Lock the relay system so we are thread safe
 *
 * @throws RelayError if something is wrong with the mutex
 */
static inline void relay_lock()
{
    if (pthread_mutex_lock(&relay_mutex) != 0) 
	throw RelayError("Could not lock relay system");
}
/**
 * Unlock the relay system
 *
 * @throws RelayError if something is wrong with the mutex
 */
static inline void relay_unlock()
{
    if (pthread_mutex_unlock(&relay_mutex) != 0) 
	throw RelayError("Could not unlock relay system");
}
/**
 * Read a single character from the relay
 * 
 * @returns The character read
 * @throws RelayError if no response within a given time or read/poll error
 */
static char read_ch(void)
{
    char ch;	// Character from the relay

    // The information for the poll
    struct pollfd poll_in[] = {
	    { relay_fd, POLLIN, 0}
    };
    struct timespec timeout = {1, 500000000};	// Timeout is 1/2 second
    if (ppoll(poll_in, 1, &timeout, NULL) <= 0) {
	syslog(LOG_ERR, "RelayErrror: Timeout when reading result");
	throw(RelayError("Timeout"));
    }

    if (read(relay_fd, &ch, 1) != 1) {
	syslog(LOG_ERR, "RelayErrror: Read failed. Errno=%d", errno);
	throw(RelayError("Read error"));
    }
    return (ch);
}
/*
 * RawRelay_send -- Send a command to the relay
 *
 * @param cmd Command to send
 *
 * @throws RelayError if unable to send a command
 */
static void RawRelay_send(const std::string& cmd)
{
    std::string full_cmd = cmd + "\r";	// The complete command to send 
    if (write(relay_fd, full_cmd.c_str(), full_cmd.length()) != 
	    static_cast<ssize_t>(full_cmd.length())) {
	syslog(LOG_ERR, "RelayError: Write result in errno %d", errno);
	throw(RelayError("Unable to write to device"));
    }

#ifdef RELAY_DEBUG
    std::cout << "RELAY OUT: " << cmd << std::endl;
#endif // RELAY_DEBUG
    for (unsigned int i = 0; i < cmd.length(); ++i) {
	char ch = read_ch();	// Character that's part of the response

	if (ch != cmd.at(i)) {
	    syslog(LOG_ERR, "RelayError Echo expected %x got %x", cmd.at(i), ch);
	    throw(RelayError("Echo error"));
	}
    }
    char ch = read_ch();
    if (ch != '\n')  {
	syslog(LOG_ERR, "RelayError Echo expected <linefeed> got %x", ch);
	throw(RelayError("Echo linefeed error"));
    }

    ch = read_ch();
    if (ch != '\r') {
	syslog(LOG_ERR, "RelayError Echo expected <return> got %x", ch);
	throw(RelayError("Echo return error"));
    }
}
/**
 * Do a relay command directly to the device
 *
 * @param cmd Command to send
 * @throws RelayError If an error occurs
 */
static void RawRelay(const std::string& cmd)
{
    if (Simulate) {
	std::cout << "RAW RELAY: " << cmd << std::endl;
	return;
    }
    relay_lock();
    RawRelay_send(cmd);

    // Get the character that's a response (should be prompt)
    char ch = read_ch();
    if (ch != '>') {
	syslog(LOG_ERR, "RelayError Prompt expected '>' got %x", ch);
	throw(RelayError("Prompt response error"));
    }
    relay_unlock();
}
/*
 * Send raw relay command and get response
 *
 * @param cmd Command to send
 * @returns The response
 * @throws RelayError if an error occurs
 */
static std::string RawRelay_response(const std::string& cmd)
{
    relay_lock();
    RawRelay_send(cmd);

    std::string result;		// Response we expect
    while (true) {
	// Get a response character
	char ch = read_ch();

	// Check for end dance
	if (ch == '\n') {
	    ch = read_ch();
	    if (ch != '\r') {
		syslog(LOG_ERR, "RelayError Expected <return> got %x", ch);
		throw(RelayError("Line feed response error"));
	    }
	    ch = read_ch();
	    if (ch != '>') {
		syslog(LOG_ERR, "RelayError Expected '>' got %x", ch);
		throw(RelayError("Prompt response error"));
	    }
	    relay_unlock();
#ifdef RELAY_DEBUG
	    std::cout << "RELAY RES: " << result << std::endl;
#endif // RELAY_DEBUG
	    return (result);
	}
	result += ch;
    }
}

/**
 * Reset the relay board.
 *
 * All relays are off
 * All GPIO set as input
 */
void RelayReset(void)
{
    RawRelay("reset");// Get the version of the relay board

    // Sets all the GPIO pins into the read state
    for (int i = 0; i < 10; ++i) 
	GpioStatus(i);
}

/**
 * Locate the relay device		
 *							
 * @returns Name of the device				
 *
 * @throws RelayError if no such device
 */
static const char* find_device(void)
{
    if (access(RELAY_DEVICE1, R_OK) == 0) return (RELAY_DEVICE1);
    if (access(RELAY_DEVICE2, R_OK) == 0) return (RELAY_DEVICE2);
    if (access(RELAY_DEVICE3, R_OK) == 0) return (RELAY_DEVICE3);
    throw(RelayError("Could not find device"));
}

/**
 * Open the relay device 
 *
 * @throws RelayError if an error occurs
 */
void RelaySetup(void)
{
    if (Simulate)
	return;

    struct termios tio;			// Terminal settings

    // Set raw mode
    memset(&tio,0,sizeof(tio));

    tio.c_iflag=0;
    tio.c_oflag=0;

    tio.c_cflag=CS8|CREAD|CLOCAL;       // 8 bits, no parity, 

    tio.c_lflag=0;

    tio.c_cc[VMIN]=1;			// Wait for at least one character
    tio.c_cc[VTIME]=5;			// Allow short time between characters

    const char* device = find_device();

    relay_fd = open(device, O_RDWR);      
    if (relay_fd < 0) 
	throw(RelayError("Could not open device "));

    cfsetospeed(&tio,B115200);            // 115200 baud
    cfsetispeed(&tio,B115200);            // 115200 baud

    if (tcsetattr(relay_fd, TCSANOW, &tio) != 0)
	throw(RelayError("Could not set speed"));

    // String to start the relay running
    static const char init_string[] = "\r\r\r";
    if (write(relay_fd, init_string, sizeof(init_string)-1) != sizeof(init_string)-1)
	throw(RelayError("Init string write error"));

    while (1) {
	// The information for the poll
	struct pollfd poll_in[] = {
		{ relay_fd, POLLIN, 0}
	};
	struct timespec timeout = {1, 500000000};	// Timeout is 1/2 second
	if (ppoll(poll_in, 1, &timeout, NULL) <= 0)
	    break;

	char ch;	// Character from the device
	if (read(relay_fd, &ch, 1) != 1) 
	    throw(RelayError("Read error -- initial sync"));
    }

    std::string ver = RawRelay_response("ver");// Get the version of the relay board
    if ((ver != "00000001") && (ver != "00000008"))
	throw(RelayError("Could not get version"));
}

/**
 * Return the status of a given relay
 *
 * @returns The result of a relay read
 *
 * @throws RelayError if an error occurs
 */
std::string RelayStatus(const unsigned int RelayNumber)
{
    if (Simulate)
	return("0");
    // The command we are using
    std::ostringstream cmd;

    cmd << "relay read " << std::hex << std::uppercase << RelayNumber << std::dec;

    // Send command, get result
    std::string result = RawRelay_response(cmd.str());
    return (result);
}
/*
 * Display the status of a given gpio
 *
 * @param gpio_number Number of the GPIO to read
 *
 * @returns The status string
 */
std::string GpioStatus(const int gpio_number)
{
    if (Simulate)
	return("1");
    // The command we are using
    std::ostringstream cmd;

    cmd << "gpio read " << gpio_number;

    // Send command, get result
    std::string result = RawRelay_response(cmd.str());
    return (result);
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
	syslog(LOG_INFO, "THREAD: %s RELAY %s: STATE: %s",
	    ThreadName, RelayInfo[RelayNumber].name,
	    (state == RELAY_STATE::RELAY_ON ? "On" : "Off"));
    }
    std::ostringstream cmd;	// Command to execute
    cmd << "relay " << 
	(state == RELAY_STATE::RELAY_ON ? "on" : "off") << ' ' <<
	std::hex << std::uppercase << static_cast<int>(RelayNumber) << std::dec;
    RawRelay(cmd.str());
}

} // Namespace
