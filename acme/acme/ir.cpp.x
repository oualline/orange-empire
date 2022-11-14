#include <string>
#include <iostream>
#include <map>

#include <sys/un.h>
#include <sys/socket.h>
#include <unistd.h>

#include "ir.h"

//< The socket created by lircd
const char* const LIRCD = "/var/run/lirc/lircd";

int ir_fd = -1;	//< File description for the ir (-1 if not connected)
/**
 * Connect to the ir socket.   Sets ir_fd.
 * On error ir_fd = -1.
 */
void ir_connect(void)
{
    struct sockaddr_un addr;	// Socket address
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, LIRCD, sizeof(addr.sun_path));

    ir_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (ir_fd < 0) {
	return;
    }
    if (connect(ir_fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {

	close(ir_fd);
	ir_fd = -1;
	return;
    }
}

/**
 * Read a string from the lircd socket
 *
 * @return the string
 */
static std::string ir_read(void)
{
    if (ir_fd < 0)
	return ("");

    char buffer[100];	// Data buffer from socket

    // read buffer, get size
    ssize_t read_size = read(ir_fd, buffer, sizeof(buffer));
    if (read_size <= 0) {
	close(ir_fd);
	ir_fd = -1;
	return ("");
    }
    // The \n in the buffer
    char* newline = strchr(buffer, '\n');
    if (newline == nullptr)
	return ("");
    *newline = '\0';
    return (buffer);
}

/**
 * Extract a key from an lircd line
 *
 * @param line The line from lirc
 *
 * @returns Key name only or "" error
 *
 * Example input: 0000000080010197 00 KEY_NEXT devinput-32
 */
static std::string ir_get_key(std::string line)
{
    // Index of the space we want
    size_t space = line.find_first_of(' ');
    if (space == std::string::npos)
	return ("");

    space = line.find_first_of(' ', space+1);
    if (space == std::string::npos)
	return ("");

    // Index of the last space
    size_t last_space = line.find_first_of(' ', space+1);
     if (last_space == std::string::npos) 
	return ("");

    return (line.substr(space+1, last_space - space -1));
}

/**
 * Given key name (string), translate into command
 */
static std::map<std::string, enum IR_CMD> cmd_map = {
    {"KEY_CHANNELDOWN", IR_CMD::TURN_OFF_IR},
    {"KEY_CHANNEL", IR_CMD::TURN_OFF_IR},
    {"KEY_CHANNELUP", IR_CMD::TURN_OFF_IR},

    {"KEY_PREVIOUS", IR_CMD::TURN_ON_IR},
    {"KEY_NEXT", IR_CMD::TURN_ON_IR},
    {"KEY_PLAY", IR_CMD::TURN_ON_IR},

    {"KEY_VOLUMEDOWN", IR_CMD::DING_ONCE},
    {"KEY_VOLUMEUP",   IR_CMD::DING_THREE},
    {"KEY_EQUAL",      IR_CMD::DING_SHAVE},

    {"KEY_0",          IR_CMD::CYCLE_10},
    {"KEY_LEFTSHIFT",  IR_CMD::CYCLE_10},
    {"KEY_RIGHTSHIFT", IR_CMD::CYCLE_10},

    {"KEY_1",          IR_CMD::CYCLE_20},
    {"KEY_2",          IR_CMD::CYCLE_20},
    {"KEY_3",          IR_CMD::CYCLE_20},

    {"KEY_4",          IR_CMD::CYCLE_30},
    {"KEY_5",          IR_CMD::CYCLE_30},
    {"KEY_6",          IR_CMD::CYCLE_30},

    {"KEY_7",          IR_CMD::ALPINE},
    {"KEY_8",          IR_CMD::BROADWAY},
    {"KEY_9",          IR_CMD::ALL_STOP},
};

/**
 * Get the command from the IR controller
 *
 * @returns Command received
 */
enum IR_CMD ir_get_command()
{
    // Get the string to find
    std::string key = ir_get_key(ir_read());

    // Get the command
    auto cmd_ptr = cmd_map.find(key);
    if (cmd_ptr == cmd_map.end())
	return (IR_CMD::COMMAND_NONE);

    return (cmd_ptr->second);
}


