/*
 * Usage:
 *	process-key [-d] [-c <config>] [-D <device>]
 */
#include <iostream>
#include <iomanip>
#include <map>

#include <cstdio>
#include <cstdlib>

#include <unistd.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <linux/input.h>

/*
 * grab_dev -- Get exclusive use of the device
 */
static void grab_dev(const int fd) 
{
    if (ioctl(fd, EVIOCGRAB, (void *)1) != 0) {
	perror("GRAB failed");
	exit(8);
    }
}
static std::string type_to_str(const int event)
{
    switch (event) {
	case EV_SYN:
	    return ("EV_SYN");
	case EV_KEY:
	    return ("EV_KEY");
	case EV_REL:
	    return ("EV_REL");
	case EV_ABS:
	    return ("EV_ABS");
	case EV_MSC:
	    return ("EV_MSC");
	case EV_SW:
	    return ("EV_SW");
	case EV_LED:
	    return ("EV_LED");
	case EV_SND:
	    return ("EV_SND");
	case EV_REP:
	    return ("EV_REP");
	case EV_FF:
	    return ("EV_FF");
	case EV_PWR:
	    return ("EV_PWR");
	case EV_FF_STATUS:
	    return ("EV_FF_STATUS");
	case EV_MAX:
	    return ("EV_MAX");
	case EV_CNT:
	    return ("EV_CNT");
	default:
	    return("Unknown");
    }
}

int main(int argc, char* argv[])
{
    const char* device = "/dev/input/by-id/usb-PoLabs_PoKeys_2.12008-if02-event-kbd";
    if (argc == 2) 
	device = argv[1];
    // Open the device
    int fd = open(device, O_RDONLY);
    if (fd < 0) {
	perror("Open error");
	exit(8);
    }
    grab_dev(fd);
    while (1) {
	struct input_event event;

	int read_size = read(fd, &event, sizeof(event));
	if (read_size <= 0) {
	    perror("Read error");
	    exit(8);
	}
	std::cout << " type " << event.type << '(' << type_to_str(event.type) << ") code " << event.code << " value " << event.value << std::endl;
    }
}
