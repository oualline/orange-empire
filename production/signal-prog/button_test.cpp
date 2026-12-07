/**
 * @brief Read and print button input
 */
#include <iostream>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <unistd.h>

#include "device.h"
#include "button.h"

/// Must match BUTTONS in button.h
static const char* const ButtonNames[] = {
    "H2",
    "W4",
    "ARM",
    "SOUTH",
    "LWW",
    "BELL",
    "UWW",
    "GRISWALD",
    "BIG_ROUND",
    "TRACK_SEMAPHORE"
};

/**
 * @brief Print each button that arrives on the input pipe
 *
 * @return Never returns
 */
int main()
{
    mkfifo(INPUT_PIPE, 0666);
    chmod(INPUT_PIPE, 0666);

    // Open the socket for this process
    int fd = open(INPUT_PIPE, O_RDWR);
    if (fd < 0) {
	std::cerr << "ERROR: Could not open input pipe" << std::endl;
	exit(EXIT_FAILURE);
    }
    while (1) {
	char input[2];	// Input from the socket

	// Read one character from input, get size
	ssize_t read_size = read(fd, input, 1);
        if (read_size == 0) {
	    std::cerr << "ERROR: EOF seen on input pipe" << std::endl;
	    exit(EXIT_FAILURE);
        }
	if (read_size != 1) {
	    std::cerr << "ERROR: Read error on input pipe" << std::endl;
	    exit(EXIT_FAILURE);
	}
	const char& ch = input[0];	// Get the character in a nice variable
	std::cout << "Input character " << ch << std::endl;

	if ((static_cast<BUTTONS>(ch) >= FIRST_BUTTON) && (static_cast<BUTTONS>(ch) <= LAST_BUTTON)) {
	    std::cout << ButtonNames[ch - static_cast<int>(FIRST_BUTTON)] << std::endl;
	}
    }
}

