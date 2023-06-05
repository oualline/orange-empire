#undef ACME_DELAY	// Delay to process commands
#include <string>
#include <iostream>
#include <map>

#include <sys/un.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>

#include "ir.h"

//< The socket created by lircd
const char* const LIRCD = "/var/run/lirc/lircd";

int ir_fd = -1;	//< File description for the ir (-1 if not connected)

std::string ir_input = "";	// Shared variable contianing input from IR receiver
volatile bool ir_input_ready = false;	// Shared variable set if ir_input valid
// Lock that protects the shared variables above
pthread_mutex_t ir_input_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t ir_input_cond = PTHREAD_COND_INITIALIZER;

/**
 * Read lines from the ir controller and dump them into
 * a shared input buffer.  Old lines will be dropped
 * as we only care about the latest one.
 */
static void* do_ir_read(void*) {
    // Outer loop
    while (true) {
	// Read the first character from the buffer
	char ch;	// Charater from the input
	std::string result = "";// Result of our read
	
	// read character, get size
	ssize_t read_size = read(ir_fd, &ch, 1);
	if (read_size <= 0) {
	    close(ir_fd);
	    ir_fd = -1;
	    return (nullptr);
	}
	// Now we have a character, build the buffer while locking it
	if (!ir_lock()) {
	    close(ir_fd);
	    ir_fd = -1;
	    return (nullptr);
	}
	result = ch;
	while (true) {
	    // read character, get size
	    read_size = read(ir_fd, &ch, 1);
	    if (read_size <= 0) {
		close(ir_fd);
		ir_fd = -1;
		return (nullptr);
	    }
	    if (ch == '\n')
		break;
	    result += ch;
	}
	// 0000000080010197 00 KEY_NEXT devinput-32
	// 0123456789012345678
	//                 ^
	if ((result.length() > 18) && 
	    (result.at(17) == '0') && 
	    (result.at(18) == '0')) {
	    ir_input = result;
	    ir_input_ready = true;
	}
	if (!ir_unlock()) {
	    close(ir_fd);
	    ir_fd = -1;
	    return (nullptr);
	}
	if (pthread_cond_signal(&ir_input_cond) != 0) {
	    std::cout << "ERROR: pthread_cond_signal failed" << std::endl;
	}
    }
}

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
    pthread_t notUsed;	// ID we don't care about
    if (pthread_create(&notUsed, nullptr, do_ir_read, nullptr) != 0) {
	close(ir_fd);
	ir_fd = -1;
	std::cerr << "Pthread create failed" << std::endl;
	return;
    }
}

/**
 * Read a string from the lircd socket
 *
 * @return the string or "" for error
 */
std::string ir_read(void)
{
    if (ir_fd < 0)
	return ("");

    std::string result;	// The result of our read
    while (!ir_input_ready) {
	if (!ir_lock()) {
	    std::cout << "ERROR: Unable to lock ir input" << std::endl;
	    return ("");
	}
	// When do we stop waiting
	struct timespec WaitTime { time(nullptr) + IR_POWER_TIMEOUT, 0};
	if (pthread_cond_timedwait(&ir_input_cond, &ir_input_lock, &WaitTime) != 0) {
	    time_t Now = time(nullptr);	// Time now
	    if (Now >= WaitTime.tv_sec) {
		if (!ir_unlock()) {
		    std::cout << "ERROR: Unable to unlock ir input: " << __LINE__ << std::endl;
		}
		return (IR_TIMEOUT_KEY);
	    }
	    std::cout << "ERROR: Unable to wait on ir condition" << std::endl;
	    if (!ir_unlock()) {
		std::cout << "ERROR: Unable to unlock ir input: " << __LINE__ << std::endl;
	    }
	    return ("");
	}
	if (time(nullptr) > WaitTime.tv_sec) {
	    if (!ir_unlock()) {
		std::cout << "ERROR: Unable to unlock ir input: " << __LINE__ << std::endl;
	    }
	    return ("TIMEOUT");
	}
	if (ir_input_ready) {
	    break;
	} 
	if (!ir_unlock()) {
	    std::cout << "ERROR: Unable to unlock ir input: " << __LINE__ << std::endl;
	}
    }

    if (!ir_input_ready) {
	std::cout << "ERROR: No ir input ready " << std::endl;
	if (pthread_mutex_unlock(&ir_input_lock) != 0) {
	    std::cout << "ERROR: Unable to unlock ir input" << std::endl;
	}
	return ("");
    }
    result = ir_input;
    ir_input_ready = false;
    if (!ir_unlock()) {
	std::cout << "ERROR: Unable to unlock ir input: " << __LINE__ << std::endl;
    }
    return (result);
}

/**
 * Extract a key from an lircd line
 *
 * @param line The line from lirc
 *
 * @returns <device>/<Key name> only or "" error
 *
 * Example input: 0000000080010197 00 KEY_NEXT devinput-32
 */
std::string ir_get_key(std::string line)
{
    // Index of the space we want
    size_t space = line.find_first_of(' ');
    if (space == std::string::npos)
	return ("");
    // 0000000080010197 00 KEY_NEXT devinput-32
    //                 ^

    space = line.find_first_of(' ', space+1);
    if (space == std::string::npos)
	return ("");

    // 0000000080010197 00 KEY_NEXT devinput-32
    //                    ^
    // Index of the last space
    size_t last_space = line.find_first_of(' ', space+1);
    if (last_space == std::string::npos) 
	return ("");

    // 0000000080010197 00 KEY_NEXT devinput-32
    //                    ^        ^
    std::string key = line.substr(space+1, last_space - space -1);
    std::string device = line.substr(last_space+1);
    return (device + "/" + key);
}


#ifdef TEST
#define DUMMY(name) static void name() { \
    std::cout << #name << std::endl; \
}
DUMMY(turn_off_ir)
DUMMY(turn_on_ir)
DUMMY(ding_once)
DUMMY(ding_three)
DUMMY(shave)

static void cycle(const unsigned int delay)
{
    std::cout << "cycle(" << delay << ")" << std::endl;
}

DUMMY(alpine)
DUMMY(broadway)
DUMMY(all_stop)

#endif // TEST

// Map key to action
typedef std::map<std::string, IR_CMD> actionMap;

static const actionMap keyToAction = {
    // Small rectangle remote
    {"mp3/KEY_CHANNELDOWN",    IR_CMD::TURN_OFF_IR},
    {"mp3/KEY_CHANNEL",        IR_CMD::TURN_OFF_IR},
    {"mp3/KEY_CHANNELUP",      IR_CMD::TURN_OFF_IR},

    {"mp3/KEY_PREVIOUS",       IR_CMD::TURN_ON_IR},
    {"mp3/KEY_NEXT",           IR_CMD::TURN_ON_IR},
    {"mp3/KEY_PLAY",           IR_CMD::TURN_ON_IR},

    {"mp3/KEY_VOLUMEDOWN",     IR_CMD::DING_ONCE},
    {"mp3/KEY_VOLUMEUP",       IR_CMD::DING_THREE},
    {"mp3/KEY_EQUAL",          IR_CMD::DING_SHAVE},

    {"mp3/KEY_0",              IR_CMD::CYCLE_10},
    {"mp3/KEY_LEFTSHIFT",      IR_CMD::CYCLE_10},
    {"mp3/KEY_RIGHTSHIFT",     IR_CMD::CYCLE_10},

    {"mp3/KEY_1",              IR_CMD::CYCLE_20},
    {"mp3/KEY_2",              IR_CMD::CYCLE_20},
    {"mp3/KEY_3",              IR_CMD::CYCLE_20},

    {"mp3/KEY_4",              IR_CMD::CYCLE_30},
    {"mp3/KEY_5",              IR_CMD::CYCLE_30},
    {"mp3/KEY_6",              IR_CMD::CYCLE_30},

    {"mp3/KEY_7",              IR_CMD::ALPINE},
    {"mp3/KEY_8",              IR_CMD::BROADWAY},
    {"mp3/KEY_9",              IR_CMD::ALL_STOP},

    // GE Universal
    {"ge.black/KEY_POWER",     IR_CMD::TURN_OFF_IR},

    {"ge.black/KEY_REWIND",    IR_CMD::CYCLE_10},
    {"ge.black/KEY_PLAY",      IR_CMD::CYCLE_10},
    {"ge.black/KEY_FASTFORWARD", IR_CMD::CYCLE_10},

    {"ge.black/KEY_RECORD",    IR_CMD::DING_ONCE},
    {"ge.black/KEY_PAUSE",     IR_CMD::DING_THREE},
    {"ge.black/KEY_STOP",      IR_CMD::DING_SHAVE},

    {"ge.black/KEY_F1",        IR_CMD::TURN_ON_IR},	// Input key
    {"ge.black/KEY_VOLUMEUP",  IR_CMD::CYCLE_30},

    {"ge.black/KEY_CHANNELUP", IR_CMD::CYCLE_20},
    {"ge.black/KEY_CHANNELDOWN", IR_CMD::DING_SHAVE},
    {"ge.black/KEY_OK",        IR_CMD::DING_SHAVE},

    {"ge.black/KEY_INFO",      IR_CMD::CYCLE_10},
    {"ge.black/KEY_VOLUMEDOWN",IR_CMD::CYCLE_10},
    {"ge.black/KEY_PREVIOUS",  IR_CMD::CYCLE_10},

    {"ge.black/KEY_1",         IR_CMD::CYCLE_20},
    {"ge.black/KEY_2",         IR_CMD::CYCLE_20},
    {"ge.black/KEY_3",         IR_CMD::CYCLE_20},

    {"ge.black/KEY_4",         IR_CMD::CYCLE_30},
    {"ge.black/KEY_5",         IR_CMD::CYCLE_30},
    {"ge.black/KEY_6",         IR_CMD::CYCLE_30},

    {"ge.black/KEY_7",         IR_CMD::ALPINE},
    {"ge.black/KEY_8",         IR_CMD::BROADWAY},
    {"ge.black/KEY_9",         IR_CMD::ALL_STOP},

    {"ge.black/KEY_DOT",       IR_CMD::DING_SHAVE},
    {"ge.black/KEY_0",         IR_CMD::DING_SHAVE},
    {"ge.black/KEY_ENTER",     IR_CMD::DING_SHAVE},
    {"",                       IR_CMD::COMMAND_NONE}
};

static std::map<IR_CMD, std::string> cmdToStr = {
#define D(X) {X, #X},
    D(IR_CMD::TURN_OFF_IR)	// Turn off the ir control
    D(IR_CMD::TURN_ON_IR)	// Turn on the ir control

    D(IR_CMD::DING_ONCE)	// Ring bell once
    D(IR_CMD::DING_THREE)	// Ring bell three times
    D(IR_CMD::DING_SHAVE)	// Play tune

    D(IR_CMD::CYCLE_10)		// Cycle light with 10 second timing
    D(IR_CMD::CYCLE_20)		// Cycle light with 20 second timing
    D(IR_CMD::CYCLE_30)		// Cycle light with 30 second timing

    D(IR_CMD::ALPINE)		// Alpine green, broadway red
    D(IR_CMD::BROADWAY)		// Broadway green, alpine red
    D(IR_CMD::ALL_STOP)		// Everyone stop

    D(IR_CMD::COMMAND_NONE)	// Could not decode command
};
#undef D
#ifdef TEST
/**
 * Process a single ir key
 *
 * @param key The key just pressed
 */
static void process_key(const std::string& key)
{
    auto action = keyToAction.find(key);
    if (action == keyToAction.end()) {
	std::cout << "ERROR: No action for key " << key << std::endl;
	return;
    }
    switch (action->second) {
	case IR_CMD::TURN_OFF_IR:
	    turn_off_ir();
	    break;

	case IR_CMD::TURN_ON_IR:
	    turn_on_ir();
	    break;

	case IR_CMD::DING_ONCE:
	    ding_once();
	    break;

	case IR_CMD::DING_THREE:
	    ding_three();
	    break;

	case IR_CMD::DING_SHAVE:
	    shave();
	    break;

	case IR_CMD::CYCLE_10:
	    cycle(10);
	    break;
    
	case IR_CMD::CYCLE_20:
	    cycle(20);
	    break;

	case IR_CMD::CYCLE_30:
	    cycle(30);
	    break;

	case IR_CMD::ALPINE:
	    alpine();
	    break;

	case IR_CMD::BROADWAY:
	    broadway();
	    break;

	case IR_CMD::ALL_STOP:
	    all_stop();
	    break;

	case IR_CMD::COMMAND_NONE:
	    break;

	default:
	    std::cout << "ERROR: Internal error.  Impossible action " <<
		static_cast<int>(action->second) << 
		"  KEY=" << key << std::endl; 
	    break;
    }
}
#endif // TEST

/**
 * IR has key data ready.  Handle same.
 *
 * @returns the command or IR_CMD::TURN_OFF_IR if error
 */
IR_CMD ir_get_command(void)
{
    std::string key;	// The key from the ir

    if (!ir_lock()) {
	return (IR_CMD::TURN_OFF_IR);
    }
    if (ir_input_ready) {
	// Get the key line
	key = ir_input;
	ir_input_ready = false;

	if (!ir_unlock()) {
	    return (IR_CMD::TURN_OFF_IR);
	}
    } else {
	if (!ir_unlock()) {
	    return (IR_CMD::TURN_OFF_IR);
	}
	key = ir_read();	// The key we just read
    }
    if (key == IR_TIMEOUT_KEY)
	return (IR_CMD::TURN_OFF_IR);

    std::string decoded = ir_get_key(key);
    if (decoded == "")
	return(IR_CMD::COMMAND_NONE);
    
    // The action for this key
    auto action = keyToAction.find(decoded);

    if (action == keyToAction.end()) {
	std::cout << "ERROR: No action for key " << key << "/" << decoded << std::endl;
	return(IR_CMD::COMMAND_NONE);
    }
    if (verbose) 
	std::cout << "INFO: Key " << key << " decoded " << decoded << " action " << cmdToStr[action->second] << std::endl;
    return (action->second);
}

#ifdef TEST
bool verbose = true;	// Chatter

int main()
{
    while (true) {
	if (ir_fd < 0) 
	    ir_connect();

	if (ir_fd < 0) {
	    std::cout << "ERROR: IR went away" << std::endl;
	    exit(8);
	}

	std::string key = ir_read();	// The key
	std::cout << "Line: " << key << std::endl;
	std::cout << "Key: " << ">" << ir_get_key(key) << "<" << std::endl;
	process_key(ir_get_key(key));
#ifdef ACME_DELAY
	for (unsigned int i = 0; i < ACME_DELAY;++i) {
	    sleep(1);
	    std::cout << '.' << std::flush;
	}
	std::cout << std::endl;
#endif // ACME_DELAY
    }
}

#endif // TEST
