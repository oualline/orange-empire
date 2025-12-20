/*
 * Run the ACME signals and 
 *
 * Run the program and and the signal works
 */
#include <iostream>
#include <sstream>

#include <syslog.h>
#include <signal.h>
#include <unistd.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/fcntl.h>

#include "buttons.h"
#include "hw.h"
#include "conf.h"
#include "common.h"

config acme_config;	// The configuraiton

// ### make common
#if 0
static int fb_fd;	// Frame buffer fd
static void* fb_ptr;	// The FB data
static const ssize_t FB_SIZE = 530432;	// Size of the frame buffer
#endif // 0

/********************************************************
 * die -- Output a message and die
 *
 * Parameters
 * 	msg The message telling us why we died
 ********************************************************/
void die(const char* const msg)
{
    std::cout << msg << std::endl;
    exit(8);
}
/********************************************************
 * byebye -- Respond to a termination and stop
 ********************************************************/
static void byebye(int)
{
    die("Terminated by signal");
}

/********************************************************
 * Starts the acme process and returns the pid of it
 *
 * Returns
 *	pid of the acme process
 ********************************************************/
static pid_t start_acme_process()
{
    if (verbose)
	std::cout << "Starting acme" << std::endl;

    if (simulate)
	return(-1);

    // Fork off the acme proces
    pid_t my_pid = fork();
    if (my_pid != 0)
	return (my_pid);

    // The arguements to the acme process
    const char* args[3] = {NULL, NULL, NULL};

    if (access("./acme", X_OK) == 0) {
	if (verbose)
	    std::cout << "start ./acme" << std::endl;
	if (!simulate)
	    execv("./acme", const_cast<char* const *>(args));
    }
    else {
	if (verbose)
	    std::cout << "start /home/garden/bin/acme" << std::endl;
	if (!simulate)
	    execv("/home/garden/bin/acme", const_cast<char* const *>(args));
    }
    return (-1);	
}
/********************************************************
<<<<<<< HEAD
 * Display an image on the screen
 *
 * Parameters
 * 	image The image to display
 *********************************************************/
#if 0
void image(const char* const image)
{
    if (verbose)
	std::cout << "Image " << image << std::endl;
    std::ostringstream file;	// Command to execute
    file << "cooked/" << image;

    int in_fd = open(file.str().c_str(), O_RDONLY);
    if (in_fd < 0)
	die("Unable to open image file ");

    if (read(in_fd, fb_ptr, FB_SIZE) != FB_SIZE)
	die("Read of input file failed");

    int code = msync(fb_ptr, FB_SIZE, 0);
    if (code != 0)
	die("msync failure");

    close(in_fd);
}
#endif // 0

/********************************************************
 * main_loop -- process everything for the outer loop
 ********************************************************/
static void main_loop()
{
#if 1
    while (true) {
	pid_t acme_pid = start_acme_process();
	waitpid(acme_pid, nullptr, 0);
    }
#else // 1
    while (true)
    {
	/*
	 * Active button
	 * 	= 0 -- Off
	 * 	= 1 -- On
	 */
	waitForInterrupt(GPIO_ACTIVE_PIN, -1);

	// If we are not active, continue
	if (digitalRead(GPIO_ACTIVE_PIN) == 0)
	    continue;

	if (verbose)
	    std::cout << "Active turned on " << std::endl;

	sleep(5);
	// Debounce the switch
	// If not active, continue
	if (digitalRead(GPIO_ACTIVE_PIN) == 0)
	    continue;

	if (verbose)
	    std::cout << "Active turned on really" << std::endl;

	tv_on();
	image("idle.fb");
	
    // Start the acme program -- get the pid
    while (true) {
	pid_t acme_pid = start_acme_process();
	waitpid(acme_pid, nullptr, 0);
    }
#endif // 1
}

/********************************************************
 * Tell user how to use this program
 ********************************************************/
static void usage()
{
    std::cout << "Usage:" << std::endl;
    std::cout << "    master [-v] [-s]" << std::endl;
    std::cout << "Options: " << std::endl;
    std::cout << "    -v -- verbose " << std::endl;
    std::cout << "    -s -- simulate " << std::endl;
    exit(8);
}
int main(int argc, char* argv[])
{
    openlog("master", 0, LOG_USER); 
    while (true) {
	int opt = getopt(argc, argv, "vs");
	if (opt < 0)
	    break;
	
	switch (opt)
	{
	    case 'v':
		verbose = true;
		break;
	    case 's':
		simulate = true;
		break;
	    default:
		usage();
	}
    }
    if (optind < argc)
	usage();

    signal(SIGTERM, byebye);

    main_loop();
    // not reached
}
