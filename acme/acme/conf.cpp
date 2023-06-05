#include <iostream>
#include <string>
#include <sstream>

#include "conf.h"

config acme_config;	// The configuraiton
/**
 * Perform a system command verbosely
 *
 * @param command Command to execute
 *********************************************************/
static void do_system(const char* const command)
{
    std::cout << "do_system(" << command << ")" << std::endl;
    system(command);
}
/**
 * Return true or false as string
 *
 * @param value The value to check
 *
 * @returns string version of the value
 */
static inline const char* BoolStr(const bool value)
{
    if (value)
	return ("True");
    return ("False");
}

/**
 * Display configuration		
 */
static void display_conf(void)
{
    std::cout << "H1 Arms " << BoolStr(acme_config.get_h1_arms()) << std::endl;
    std::cout << "H2 Arms " << BoolStr(acme_config.get_h2_arms()) << std::endl;
    std::cout << "Demo: " << acme_config.get_demo_name() << std::endl;
    std::cout << "Arm time (1/10 second) -- Advanced: " << acme_config.get_arm_time() << std::endl;
}
/*
 * Set the arm time				
 */
static void arm_time(void)
{
    std::cout << "Current arm time (in 1/10 seconds) " << acme_config.get_arm_time() << std::endl;
    std::cout << std::endl;
    std::cout << "WARNING WARNING WARNING" << std::endl;
    std::cout << std::endl;
    std::cout << "Setting the arm time to a bad value can wear out the motors on the sign" << std::endl;
    std::cout << std::endl;
    std::cout << "Please type \"Yes\" to indicate that you are willing" << std::endl;
    std::cout << "to take responsiblity for your actions." << std::endl;

    // Get the confirmation string
    std::string confirm;
    std::getline(std::cin, confirm);
    if (confirm != "Yes")
    {
	std::cout << "Not confirmed" << std::endl;
	return;
    }

    std::cout << "Arm time in 1/10 of a second: ";
    std::string arm_time_str;	// Arm time as string
    std::getline(std::cin, arm_time_str);
    for (auto ch: arm_time_str)
    {
	if (!isdigit(ch)) {
	    std::cout << "Illegal number -- time unchanged" << std::endl;
	    return;
	}
    }
    // The arm time as initeger
    uint32_t arm_time = atol(arm_time_str.c_str());
    if (arm_time > 200) {
	std::cout << "Number exceeds limit -- time unchanged" << std::endl;
	return;
    }
    acme_config.set_arm_time(arm_time);
}
/**
 * Set the volume 
 */
static void volume(void)
{
    std::cout << "Volume (in %) [0-100]" << std::flush;

    std::string volume_percent;		// Volume as string
    std::getline(std::cin, volume_percent);
    for (auto ch: volume_percent)
    {
	if (!isdigit(ch)) {
	    std::cout << "Illegal number -- time unchanged" << std::endl;
	    return;
	}
    }
    // The arm time as initeger
    uint32_t volume_num = atol(volume_percent.c_str());
    if (volume_num > 100) {
	std::cout << "Number exceeds limit -- volume unchanged" << std::endl;
	return;
    }
    std::ostringstream cmd;	// Command to set sound level
    cmd << "amixer set PCM -- " << volume_num << "%" << std::endl;;

    // Execute the command
    do_system(cmd.str().c_str());

    // Write the configuraiton file
    std::ofstream vol_file("vol_cmd.sh");
    if (!vol_file.bad()) {
	vol_file << cmd.str();
	vol_file.close();
    }
}
/**
 * Set the demo type			
 */
static void set_demo(void)
{
    std::cout << "Set demo type" << std::endl;
    std::cout << "l -- Long demo" << std::endl;
    std::cout << "s -- Short demo" << std::endl;
    std::cout << "w -- Windy demo (lightly only)" << std::endl;
    std::cout << "Demo type: ";


    std::string DemoType;	// Demo type
    std::getline(std::cin, DemoType);
    if (DemoType.length() == 0)
	return;
    switch (DemoType.at(0))
    {
	case 'l':
	    std::cout << "Setting long demo" << std::endl;
	    acme_config.set_demo_name("long");
	    break;
	case 's':
	    std::cout << "Setting short demo" << std::endl;
	    acme_config.set_demo_name("short");
	    break;
	case 'w':
	    std::cout << "Setting wind demo" << std::endl;
	    acme_config.set_demo_name("wind");
	    break;
	default:
	    std::cout << "Leaving demo setting unchanged" << std::endl;
	    break;
    }
}

static void process_terminal(void)
{
    while (true) {
	std::cout << "d -- Configure demo type" << std::endl;
	std::cout << "v -- Set volume" << std::endl;
	std::cout << "q -- Exit program" << std::endl;
	std::cout << "" << std::endl;
	std::cout << "1 -- Disable Alpine Arms" << std::endl;
	std::cout << "2 -- Enable Alpine Arms" << std::endl;
	std::cout << "9 -- Disable Broadway Arms" << std::endl;
	std::cout << "0 -- Enable Broadway Arms" << std::endl;
	std::cout << "" << std::endl;
	std::cout << "A -- configure arm motor time (expert)" << std::endl;
	std::cout << "q -- Quit program" << std::endl;
	std::cout << "Command: ";

	std::string Cmd;
	std::getline(std::cin, Cmd);
	if (Cmd.length() == 0) {
	    display_conf();
	    continue;
	}

	switch (Cmd.at(0))
	{
	    case 'q':
	    case 'Q':
		return;
	    case 'A':
		arm_time();
		break;
	    case 'v':
		volume();
		break;
	    case 'd':
		set_demo();
		break;
	    case '1':
		acme_config.set_h1_arms(false);
		break;
	    case '2':
		acme_config.set_h1_arms(true);
		break;
	    case '9':
		acme_config.set_h2_arms(false);
		break;
	    case '0':
		acme_config.set_h2_arms(true);
		break;
	    default:
		std::cout << "Can not understand command" << std::endl;
		break;
	}
	display_conf();
    }
}


int main()
{
    process_terminal();
    return (0);
}
