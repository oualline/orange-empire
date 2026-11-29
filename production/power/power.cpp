/*
 * Power -- Start the signal garden program.
 *
 * Note: Used to turn on and off power.  No more.
 */
static const char* const BUTTON_PROG = "/home/garden/bin/button_avr";
#include <iostream>
#include <fstream>
#include <cstdlib>

#include <syslog.h>
#include <signal.h>
#include <unistd.h>

#include <wiringPi.h>

bool stdout_log = false;	// Send log messages to stdout

// Garden pid file
#define GARDEN_PID  "/var/run/garden.pid"
#define BUTTON_PID  "/var/run/button.pid"

static const int START_HOUR = 8;	// Turn on at 8am
static const int STOP_HOUR = 19;	// Stop at 7pm

static const int OVER_POWER_ON = 24;	// Pin to read the power on override
static const int OVER_POWER_OFF = 22;	// Pin to read the power off override

static const int POWER_CONTROL = 23;	// Power control bit

/*
 * start_garden -- Start the garden program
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
/*
 * start_button -- Start the button program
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
