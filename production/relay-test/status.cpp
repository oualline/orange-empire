/**
 * @brief Print the contents of the shared memory status block
 *
 * \page Status
 *
 * Lists everything in the shared memory written by garden, relay-test
 * or acme.  It must be compiled with the same RELAY_xxx define as the
 * program that is running:
 *
 * - signal-prog/status            -- garden (-DRELAY_GARDEN)
 * - relay-test/status (garden)    -- relay-test built with -DRELAY_GARDEN
 * - relay-test/status (acme)      -- relay-test built with -DRELAY_ACME
 * - acme/status                   -- acme (-DRELAY_ACME)
 *
 * Usage: status
 */
#include <iostream>
#include <iomanip>

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "status.h"

/// Names of the relays, generated from RELAY_LIST
static const char* const RelayNames[] = {
#define D(P1, P2, P3, P4, P5) P2	// Pick the description out of RELAY_LIST
    RELAY_LIST
#undef D
};
static_assert(sizeof(RelayNames) / sizeof(RelayNames[0]) == RELAY_COUNT,
	"RELAY_LIST and LAST_RELAY do not agree");

#ifdef STATUS_EXTENDED
/// Names of the switches indexed by SWITCHES
static const char* const SwitchNames[] = {
    "Silent switch"		// SWITCHES::SILENT
};
static_assert(sizeof(SwitchNames) / sizeof(SwitchNames[0]) == SWITCH_COUNT,
	"SwitchNames and SWITCHES do not agree");
#endif // STATUS_EXTENDED

/**
 * @brief Map the status memory read only
 *
 * Exits with an error message on failure.
 *
 * @return Pointer to the status memory
 */
static const struct SharedStatus* StatusOpen(void)
{
    int SharedMemFd = shm_open(STATUS_NAME, O_RDONLY, 0);
    if (SharedMemFd < 0) {
	std::cerr << "ERROR: Unable to open shared memory " << STATUS_NAME << ": " <<
	    strerror(errno) << std::endl;
	std::cerr << "       Is the program running?" << std::endl;
	exit(EXIT_FAILURE);
    }
    struct stat SharedInfo;	// Information on the object, for the size
    if (fstat(SharedMemFd, &SharedInfo) != 0) {
	std::cerr << "ERROR: Unable to stat shared memory " << STATUS_NAME << ": " <<
	    strerror(errno) << std::endl;
	exit(EXIT_FAILURE);
    }
    if (static_cast<size_t>(SharedInfo.st_size) != sizeof(struct SharedStatus)) {
	std::cerr << "ERROR: Shared memory " << STATUS_NAME << " is " << SharedInfo.st_size <<
	    " bytes, expected " << sizeof(struct SharedStatus) << std::endl;
	std::cerr << "       It was created by a different program." << std::endl;
	exit(EXIT_FAILURE);
    }
    // Create the shared memory component
    const void* SharedMemoryStatus = mmap(nullptr, sizeof(struct SharedStatus), PROT_READ, MAP_SHARED, SharedMemFd, 0);
    close(SharedMemFd);
    if (SharedMemoryStatus == MAP_FAILED) {
	std::cerr << "ERROR: Unable to map shared memory " << STATUS_NAME << ": " <<
	    strerror(errno) << std::endl;
	exit(EXIT_FAILURE);
    }
    return (static_cast<const struct SharedStatus*>(SharedMemoryStatus));
}

/**
 * @brief Print the status
 *
 * @param argc Number of arguments
 * @param argv The arguments (none allowed)
 * @return Exit status
 */
int main(int argc, char* const argv[])
{
    if (argc != 1) {
	std::cerr << "Usage: " << argv[0] << std::endl;
	exit(EXIT_FAILURE);
    }
    // Make a copy so the values don't change while we print them
    const struct SharedStatus Status = *StatusOpen();
    if (Status.Magic != STATUS_MAGIC) {
        std::cout << "ERROR: Bad magic number " <<
		std::hex << std::setw(8) << std::setfill('0') << Status.Magic << " Should be " <<
		std::hex << std::setw(8) << std::setfill('0') << STATUS_MAGIC << std::endl;
	exit(EXIT_FAILURE);
    }

    std::cout << "Relays:" << std::endl;
    for (unsigned int i = 0; i < RELAY_COUNT; ++i) {
	std::cout << "  " << std::setw(2) << i << " " <<
	    std::left << std::setw(28) << RelayNames[i] << std::right <<
	    (Status.RelayStatus[i].State == RELAY_STATE::RELAY_ON ? "ON" : "off") << std::endl;
    }
#ifdef STATUS_EXTENDED
    std::cout << "Switches:" << std::endl;
    for (unsigned int i = 0; i < SWITCH_COUNT; ++i) {
	std::cout << "  " << std::left << std::setw(31) << SwitchNames[i] << std::right <<
	    (Status.SwitchStatus[i].Status == GPIO_STATE::GPIO_ON ? "ON" : "off") << std::endl;
    }

    std::cout << "Button log (newest first):" << std::endl;
    bool any = false;	// Did we print anything
    for (unsigned int i = 0; i < BUTTON_LOG_SIZE; ++i) {
	const struct ButtonLog& Entry = Status.ButtonLog[i];
	if (Entry.When == 0)
	    continue;
	struct tm when_tm;	// Time broken down
	char when_str[40];	// Time as a string
	localtime_r(&Entry.When, &when_tm);
	strftime(when_str, sizeof(when_str), "%Y-%m-%d %H:%M:%S", &when_tm);
	std::cout << "  " << when_str << "  button " << Entry.Button << std::endl;
	any = true;
    }
    if (!any)
	std::cout << "  (none)" << std::endl;
#endif // STATUS_EXTENDED
    return (0);
}
