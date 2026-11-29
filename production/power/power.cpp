/**
 * @brief Start the signal garden program.
 *
 * @note Used to turn on and off power.  No more.
 */
static const char* const BUTTON_PROG = "/home/garden/bin/button_avr";	///< Button input program
#include <iostream>
#include <fstream>
#include <cstdlib>

#include <syslog.h>
#include <signal.h>
#include <unistd.h>

#include <wiringPi.h>

bool stdout_log = false;	///< Send log messages to stdout

#define GARDEN_PID  "/var/run/garden.pid"	///< Garden pid file
#define BUTTON_PID  "/var/run/button.pid"	///< Button program pid file

/**
 * @brief Start the garden program
 */
static void start_garden(void) {
    system("chmod a+rw /dev/ttyACM0");
    system("chmod a+rw /dev/input/by-id/usb-PoLabs*");

    pid_t pid = fork();
    if (pid != 0)
	return;
    openlog("power", stdout_log ? LOG_PERROR : 0, LOG_USER); 
    syslog(LOG_INFO, "Start garden (pid=%d)", pid);
#if 1
    execl("/home/garden/bin/keep_running",
	    "keep_running",
	    "-p" GARDEN_PID,
	    "/home/garden/bin/garden",
	    NULL);
#else
    execl("/home/garden/bin/garden",
	  "-s", "-d", "-v",
	    NULL);
#endif
    return;
}
/**
 * @brief Start the button program
 */
static void start_button(void) {

    pid_t pid = fork();
    if (pid != 0)
	return;

    openlog("power", stdout_log ? LOG_PERROR : 0, LOG_USER); 
    syslog(LOG_INFO, "Start button (pid=%d)", pid);
    execl("/home/garden/bin/keep_running",
	    "keep_running",
	    "-p" BUTTON_PID,
	    BUTTON_PROG,
	    NULL);
}
/**
 * @brief Start the garden and button programs, then wait forever
 *
 * @param argc Number of arguments
 * @param argv The arguments (-s log to stdout)
 * @return Never returns
 */
int main(int argc, char* argv[])
{
    if (geteuid() != 0) {
	std::cout << "I need root" << std::endl;
	exit(8);
    }
    //	-- s log to stdout
    int opt;	// Option we are looking
    while ((opt = getopt(argc, argv, "s")) != -1) {
	switch (opt) {
	    case 's':
		stdout_log = true;
		break;
	    default: /* '?' */
		std::cerr << "Unknown option " << std::endl;
		exit(8);
	}
    }
    // Open up the syslog system
    openlog("power", stdout_log ? LOG_PERROR : 0, LOG_USER); 
    syslog(LOG_INFO, "Starting power program");

    start_garden();
    start_button();
    while (true) {
	sleep(1000);
    }
}
