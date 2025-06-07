#ifndef __IR_H__
#define __IR_H__
extern void ir_connect(void);	// Connect with the IR receiver
extern int ir_fd;	        // File description for the ir (-1 if not connected)

/**
 * All the commands that can come from the IR receiver
 */
enum class IR_CMD {
    TURN_OFF_IR,	///< Turn off the ir control
    TURN_ON_IR,		///< Turn on the ir control

    DING_ONCE,		///< Ring bell once
    DING_THREE,		///< Ring bell three times
    DING_SHAVE,		///< Play tune

    CYCLE_10,		///< Cycle light with 10 second timing
    CYCLE_20,		///< Cycle light with 20 second timing
    CYCLE_30,		///< Cycle light with 30 second timing

    ALPINE,		///< Alpine green, broadway red
    BROADWAY,		///< Broadway green, alpine red
    ALL_STOP,		///< Everyone stop

    LONG_DEMO,		///< Perform the long demo

    COMMAND_NONE,	///< Could not decode command
};
static const time_t IR_POWER_TIMEOUT = (60 * 60);	// IR timeout in seconds
//static const time_t IR_POWER_TIMEOUT = (60);		// IR timeout in seconds (debug)
static const char* const IR_TIMEOUT_KEY = "TIMEOUT";	// "key" sent when we timeout

// The function to process the keys
extern IR_CMD ir_get_command();
extern bool verbose;	// Do we chatter

extern std::string ir_input;	// Shared variable contianing input from IR receiver
extern volatile bool ir_input_ready;	// Shared variable set if ir_input valid
// Lock that protects the shared variables above
extern pthread_mutex_t ir_input_lock;

/** 
 * Lock the ir mutex 
 * @return true if worked.
 */
static inline bool ir_lock(void)
{
    if (pthread_mutex_lock(&ir_input_lock) == 0) 
	return (true);
    std::cout << "ERROR: Unable to lock ir input" << std::endl;
    return (false);
}
/** 
 * Unock the ir mutex 
 * @return true if worked.
 */
static inline bool ir_unlock()
{
    if (pthread_mutex_unlock(&ir_input_lock) == 0) 
	return (true);
    std::cout << "ERROR: Unable to unlock ir input" << std::endl;
    return (false);
}

#endif  // __IR_H__
