/**
 * @brief Interactive relay test program
 *
 * \page Relay Test
 *
 * Test the relays and the relay class
 *
 * Interactive program that allows for the exercie
 * of the relays.
 */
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

#include "relay.h"
#include "status.h"
#ifndef RELAY_TEST	// We are the test program
#error RELAY_TEST not defined
#endif // RELAY_TEST
/**
 * @brief Print the status of each relay an input
 */
static void status(void)
{
#ifdef RELAY_GARDEN
    for (unsigned int i = 0; i <= 16; ++i) {
	std::cout << "Original Relay " << i << " state " << 
		OrigRelay::RelayStatus(i) << std::endl;
    }
#else // RELAY_GARDEN
    std::cout << "Not implemented" << std::endl;
#endif // RELAY_GARDEN


}

/**
 * @brief Send an on/off command to a relay.
 *
 * @param RelayName String whose first character is the relay command character
 * @param State State to change the relay to
 */
static void CmdRelay(const std::string& RelayName, enum RELAY_STATE State)
{
    if (RelayName.length() < 1) {
	std::cout << "ERROR: No relay name specified" << std::endl;
	return;
    }
    for (unsigned int i = 0; RelayInfo[i].name != nullptr; ++i) {
	if (RelayName.at(0) == RelayInfo[i].RelayChar) {
	    SetRelay("test", static_cast<RELAY_NAME>(i), State);
	    return;
	}
    }
    std::cout << "ERROR: No such relay " << RelayName.at(0) << std::endl;
}
/**
 * @brief List the relays and their command characters
 */
static void ListRelays(void)
{
    // Loop through each relay listing them
    for (unsigned int i = 0; RelayInfo[i].name != nullptr; ++i) {
	std::cout << RelayInfo[i].RelayChar << " " << RelayInfo[i].name << std::endl;
    }
}
/**
 * @brief Display help text
 */
static void help(void)
{
    std::cout << "? -- Help" << std::endl;
    std::cout << "l -- List relays" << std::endl;
    std::cout << "+<relay> -- Turn relay on " << std::endl;
    std::cout << "-<relay> -- Turn relay off " << std::endl;
    std::cout << "s -- Status " << std::endl;
    std::cout << "r -- Reset " << std::endl;
    std::cout << "q -- Quit " << std::endl;
}
/**
 * @brief Set up the relays and process commands from the user
 *
 * @param argc Number of arguments
 * @param argv The arguments: -s\<o12\> simulate, -v\<o12\> verbose
 * @return Never returns (exits on the q command)
 */
int main(int argc, char* argv[])
{
    while (true) {
	// Get the next option
	int opt = getopt(argc, argv, "sv");
	if (opt < 0)
	    break;
	switch (opt) {
	    case 's':
#ifdef RELAY_ACME
		GpioRelay::Simulate = true;
#endif // RELAY_ACME
#ifdef RELAY_GARDEN
		OrigRelay::Simulate = true;
		Saint1.Simulate = true;
		Saint2.Simulate = true;
#endif // RELAY_GARDEN
		break;
	    case 'v':
#ifdef RELAY_ACME
		GpioRelay::Verbose = true;
#endif // RELAY_ACME
#ifdef RELAY_GARDEN
		OrigRelay::Verbose = true;
		Saint1.Verbose = true;
		Saint2.Verbose = true;
#endif // RELAY_GARDEN
		break;
	    default: /* '?' */
		std::cerr << "Usage: " << argv[0] << "[-s] [-v] " << std::endl;
		exit(EXIT_FAILURE);
	}
    }
    openlog("relay_test", LOG_PERROR, LOG_USER);

#ifdef RELAY_ACME
    GpioRelay::RelaySetup();
#endif // RELAY_ACME
#ifdef RELAY_GARDEN
    OrigRelay::RelaySetup();
    Saint1.Init();
    Saint2.Init();
#endif // RELAY_GARDEN

    // Status memory for the status program.  For RELAY_GARDEN the
    // switch and button log entries are left zero (garden owns them).
    struct SharedStatus* const Status = StatusCreate();
    RelayStatusInit(Status != nullptr ? Status->RelayStatus : nullptr);

    while (1) {
	std::cout << "Cmd: " << std::flush;

	std::string cmd;	// Command from the user
	// Get the command
	std::getline(std::cin, cmd);
	if (cmd.length() <= 0) {
	    help();
	    continue;
	}
	switch (cmd.at(0)) {
	    case 'l':
		ListRelays();
		break;
	    case 's':
		status();
		break;
	    case '+':
		CmdRelay(cmd.substr(1), RELAY_STATE::RELAY_ON);
		break;
	    case '-':
		CmdRelay(cmd.substr(1), RELAY_STATE::RELAY_OFF);
		break;
	    case 'r':
#ifdef RELAY_GARDEN
		OrigRelay::RelayReset();
		RelayStatusReset(OrigRelay::Relay);
#elif RELAY_GPIO
		OrigRelay::RelayReset();
#endif // RELAY_GPIO
		break;
	    case 'q':
		exit(0);
	    default:
		help();
		break;
	}
    }
}
