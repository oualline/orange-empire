#undef LOW_NOISE // Not quite working
/**
 * @brief Run the signal garden.
 *
 * Input comes in through:
 *    1) A socket connected to the input handler
 *    2) From an external socket (debug, maintenance)
 *    3) Console thread (debugging only)
 *
 * The system responds to the incoming events and runs the signals.
 *
 */

#include <iostream>
#include <map>
#include <sstream>
#include <mutex>
#include <memory>

#include <cstdio>
#include <cstring>

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <net/if.h>
#include <netinet/in.h>
#include <semaphore.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <syslog.h>
#include <sys/socket.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <sys/poll.h>


#include "relay.h"
#include "gpio.h"
#define GEN_PIN
#define GEN_INFO
#include "gpio-list.h"
#include "status.h"
#include "device.h"
#include "button.h"

bool verbose = false;		///< Chatter
static bool debug = false;	///< Do not go into background

/*------------------------------------------------------*/
/*------------------------------------------------------*/
// Configuration
/*------------------------------------------------------*/
/*------------------------------------------------------*/

/// Shared memory status block (nullptr if it could not be created)
static struct SharedStatus* Status = nullptr;
static const unsigned int SWITCH_POLL = 1;	///< Seconds between switch status updates
						
// H2 Signal
static const int H2_WAIT = 5;	///< Turn lunar for 5 seconds

// Crossing arm
static const int XING_WAIT = 20;///< Come down for 20 seconds

// Track cars
static const int CAR_WAIT = 6;	///< Track cars move from indicator to indicator every 6 seconds

// 4 White lights
static const int W3_WAIT = 5;	///< Wait five seconds between changes
// 3 Color lights
static const int C3_WAIT = 5;	///< Wait five seconds between changes

// Wig Wag / Bell wait
static const int WW_WAIT = 15;	///< Longer time for wig wag
static const int BELL_WAIT = 2;	///< Shorter time for bells
static const time_t AFTER_BELL = 15;	///< Sleep after ringing bell
static const time_t AFTER_WW = 15;	///< Sleep after ringing doing wig wag


// Noise reduction wait
static const int NOISE_WAIT = 5;	///< 5 seconds each noise reduction step


/// Function that runs a signal handler thread
typedef void *(*thread_function) (void *);

/// List of all the handlers
enum class HANDLER_ID {
    HANDLE_H2,		///< H2 dwarf spotlight at entrance
    HANDLE_W4,		///< 4 White light indicator (dwarf)
    HANDLE_ARM,		///< Crossing arm

    // South
    HANDLE_C3,		///< 3 color lights (set)

    // East
    HANDLE_LWW,		///< Lower quadrant wig wag
    HANDLE_BELL,	///< Crossing bell
    HANDLE_UWW,		///< Upper quadrant wig wag

    // West
    HANDLE_GRISWALD,	///< Griswald rotating banner
    HANDLE_ROUND,	///< Big round signal
    HANDLE_CAR,		///< Track car indicator

    HANDLE_NOISE,	///< Noise supression function
    HANDLE_LAST		///< Last handler (not a real item)
};
/// Names of the buttons listed above (must stay sinked).
static const char* const BUTTON_NAMES[] = {
    "H2 Dwarf",
    "4 White",
    "Crossing arm",
    "3C color signal pair",
    "LWW",
    "Bell",
    "UWW",
    "Griswald",
    "Big round",
    "Track Cars",
    nullptr
};

static const HANDLER_ID HANDLE_FIRST = HANDLER_ID::HANDLE_H2;	///< First handler

/// Check the BUTTONS definition in buttons.h
/// Must match handler_array below
static HANDLER_ID button_handler_map[] = {
    // North side
    HANDLER_ID::HANDLE_H2,	// [0] H2 dwarf spotlight at entrance
    HANDLER_ID::HANDLE_W4,	// [1] 4 White light indicator (dwarf)
    HANDLER_ID::HANDLE_ARM,	// [2] Crossing arm

    // South
    HANDLER_ID::HANDLE_C3,	// [3] 3 color lights (set) -- South / san diego

    // East
    HANDLER_ID::HANDLE_LWW,	// [4] Lower quadrant wig wag
    HANDLER_ID::HANDLE_BELL,	// [5] Crossing bell 
    HANDLER_ID::HANDLE_UWW,	// [6] Upper quadrant wig wag

    // West
    HANDLER_ID::HANDLE_GRISWALD, // [7] Griswald`
    HANDLER_ID::HANDLE_ROUND,	// [8] 3 color lights (set) -- North / near office
    HANDLER_ID::HANDLE_CAR,	// [9] Track car indicator
};

/**
 * @brief Information about one signal handler thread
 */
struct handler_info {
    thread_function funct;	///< Function to handle the item
    sem_t sem;			///< Semaphore that controls us
    const char* const name;	///< Name of the handler
    enum HANDLER_ID id;		///< ID Number of the handler
};

#ifdef LOW_NOISE
/// The "Low sound" switch (was wiringPi pin 1)
static const char* const SWITCH_LOW_NOISE = "GPIO18";
static GpioPin LowNoiseGPIO(SWITCH_LOW_NOISE);	///< The pin for the low noise switch

static volatile bool LowNoiseActive = false;	///< Are we in the low noise routine
#else // LOW_NOISE
static const bool LowNoiseActive = false;		///< We don't have low noise
#endif // LOW_NOISE

/// Are the signals under control of the low noise function
static enum class SIGNAL_MODE {SIGNAL_NORMAL, SIGNAL_LOW_NOISE} signal_mode = SIGNAL_MODE::SIGNAL_NORMAL;

/**
 * @brief Clear all pending semaphores
 *
 * @param sem Semaphore to deal with
 */
static void sem_clear(sem_t* const sem)
{
    while (sem_trywait(sem) == 0) 
        // cppcheck-suppress redundantContinue ; empty loop body is intentional
	continue;
}

/**
 * @brief Wait the specified amount of time or until a semaphore is triggered
 *
 * @param sem Semaphore
 * @param wait How long to wait
 */
static void sem_wait_time(sem_t* const sem, const time_t wait)
{
    struct timespec wait_time;	// Time we are going wait until

    wait_time.tv_sec = time(nullptr) + wait;
    wait_time.tv_nsec = 0;
    sem_timedwait(sem, &wait_time);
}
static void* handle_h2(void* const me_v);
static void* handle_w4(void* const me_v);
static void* handle_c3(void* const me_v);
static void* handle_car(void* const me_v);
static void* handle_lww(void* const me_v);
static void* handle_uww(void* const me_v);
static void* handle_bell(void* const me_v);
static void* handle_arm(void* const me_v);
static void* handle_griswald(void* const me_v);
static void* handle_round(void* const me_v);
#ifdef LOW_NOISE
static void* handle_noise(void* const me_v);
#else // LOW_NOISE
/**
 * @brief Low noise handler (stub -- LOW_NOISE is disabled)
 * @return nullptr
 */
static void* handle_noise(void* const /*me_v*/){ return (nullptr);}
#endif // LOW_NOISE
/**
 * @brief Array containing all the signal handlers
 */
static struct handler_info handler_array[] = {
    {
	handle_h2,		// 0
	{{0}},
	"h2",
	HANDLER_ID::HANDLE_H2
    }, {
	handle_w4,		// 1
	{{0}},
	"w4",
	HANDLER_ID::HANDLE_W4
    }, {
	handle_arm,		// 2
	{{0}},
	"arm",
	HANDLER_ID::HANDLE_ARM
    }, {
	handle_c3,		// 3
	{{0}},
	"c3",
	HANDLER_ID::HANDLE_C3
    }, {
	handle_lww,		// 4
	{{0}},
	"lww",
	HANDLER_ID::HANDLE_LWW
    }, {
	handle_bell,		// 5
	{{0}},
	"bell",
	HANDLER_ID::HANDLE_BELL
    }, {
	handle_uww,		// 6
	{{0}},
	"uww",
	HANDLER_ID::HANDLE_UWW
    }, {
	handle_griswald,	// 7
	{{0}},
	"griswald",
	HANDLER_ID::HANDLE_GRISWALD
    }, {
	handle_round,		// 8
	{{0}},
	"round",
	HANDLER_ID::HANDLE_ROUND
    }, {
	handle_car,		// 9
	{{0}},
	"car",
	HANDLER_ID::HANDLE_CAR
    }, {
	handle_noise,		// 10
	{{0}},
	"noise",
	HANDLER_ID::HANDLE_NOISE
    }, {
	NULL,			// 11
	{{0}},
	"End Of List",
	HANDLER_ID::HANDLE_LAST
    }
};

/**
 * @brief Push a button
 *
 * @param id The handler to trigger
 * @return the result of the push
 */
static std::string push(HANDLER_ID id)
{
    if (sem_post(&handler_array[static_cast<unsigned int>(id)].sem) == -1) {
	syslog(LOG_ERR, "ERROR: sem_post failed -- abort");
	exit(8);
    }
    return ("OK");
}
/**
 * @brief Set a relay to the given state
 *
 * @param ThreadName Name of the current thread
 * @param Relay Relay ID
 * @param State State to set the relay to
 */
static void relay(const char* const ThreadName, const RELAY_NAME Relay, const RELAY_STATE State)
{
    SetRelay(ThreadName, Relay, State);
}
/**
 * @brief Read the silent switch and record it in the status memory
 *
 * @return The state of the switch
 */
static GPIO_STATE get_silent(void)
{
    const GPIO_STATE State = GPin(GPIO_ENUM::SILENT_SWITCH).Get();	// Current switch state
    if (Status != nullptr)
	Status->SwitchStatus[gIndex(GPIO_ENUM::SILENT_SWITCH)].Status = State;
    return (State);
}
/**
 * @brief Keep the switch status up to date
 *
 * @return Never returns
 */
static void* switch_thread(void*)
{
    while (true) {
	get_silent();
	sleep(SWITCH_POLL);
    }
    return (nullptr);
}
/**
 * @brief Add a button press to the button log (newest first)
 *
 * @param button The button that was pressed
 */
static void log_button(const char button)
{
    static std::mutex log_lock;	// Input and command threads both log

    if (Status == nullptr)
	return;
    std::lock_guard<std::mutex> guard(log_lock);
    // Push everything down one, dropping the oldest
    memmove(&Status->ButtonLog[1], &Status->ButtonLog[0],
	    sizeof(Status->ButtonLog[0]) * (BUTTON_LOG_SIZE - 1));
    Status->ButtonLog[0].Button = button;
    Status->ButtonLog[0].When = time(nullptr);
}
/**
 * @brief Handle the h2 signal
 *
 * When the button is pressed, turn the signal red for a few seconds.
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_h2(void* me_v) {
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	relay(me->name, RELAY_NAME::H2, RELAY_STATE::RELAY_OFF);
	sem_clear(&me->sem);
	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "h2: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}
	relay(me->name, RELAY_NAME::H2, RELAY_STATE::RELAY_ON);
	sem_wait_time(&me->sem, H2_WAIT);
    }
    return (NULL);
}


/**
 * @brief Generic function to handle all wig wags and bell
 *
 * @param me Information about me
 * @param relay_id Relay to turn on and off
 * @param WaitTime Time to sound the item in seconds
 * @param AfterTime Time to wait afterwards in seconds
 */
static void generic_ww(
	struct handler_info* const me, 
	const RELAY_NAME relay_id, 
	const int WaitTime = WW_WAIT,
	const time_t AfterTime = 0)
{
    static std::mutex ww_lock;	// Lock so only one ww (or bell) at a time

    while (true) {
	sem_clear(&me->sem);
	relay(me->name, relay_id, RELAY_STATE::RELAY_OFF);

	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "%s: ERROR: Semaphore failed -- abort ", me->name);
	    exit(8);
	}
	if (get_silent() == GPIO_STATE::GPIO_ON) {
	    continue;
	}
#ifdef LOW_NOISE
	if (LowNoiseActive)
	    continue;

	if (LowNoiseGPIO.Get()) {
	    LowNoiseActive = true;
	    LowNoiseStart();
	}
#endif // LOW_NOISE
	if (!ww_lock.try_lock()) {
	    syslog(LOG_WARNING, "Could run %s.  Locked by someone else", me->name);
	    continue;
	}
	syslog(LOG_INFO, "Running %s", me->name);

	// Display turn on relay
	relay(me->name, relay_id, RELAY_STATE::RELAY_ON);
	sleep(WaitTime);
	relay(me->name, relay_id, RELAY_STATE::RELAY_OFF);
	if ((AfterTime != 0) && (!LowNoiseActive)) {
	    sleep(AfterTime);
	}
#ifdef LOW_NOISE
	if (LowNoiseActive)
	    LowNoiseStop();
#endif // LOW_NOISE
	ww_lock.unlock();
    }
}
/**
 * @brief Handle lower wig wag
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_lww(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);

    generic_ww(me, RELAY_NAME::LWW, WW_WAIT, AFTER_WW);
    return (NULL);
}
/**
 * @brief Handle upper wig wag
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_uww(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);

    generic_ww(me, RELAY_NAME::UWW, WW_WAIT, AFTER_WW);
    return (NULL);
}
/**
 * @brief Handle crossing bell
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_bell(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);

    generic_ww(me, RELAY_NAME::BELL, BELL_WAIT, AFTER_BELL);
    return (NULL);
}
/**
 * @brief Handle crossing arm
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_arm(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	relay(me->name, RELAY_NAME::XING_LIGHT, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::XING_BELL, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::XING_ARM, RELAY_STATE::RELAY_ON);
	sem_clear(&me->sem);
	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "arm: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}
	if (get_silent() == GPIO_STATE::GPIO_OFF) {
	    relay(me->name, RELAY_NAME::XING_BELL, RELAY_STATE::RELAY_ON);
	}
	relay(me->name, RELAY_NAME::XING_LIGHT, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::XING_ARM, RELAY_STATE::RELAY_OFF);
	sleep(XING_WAIT);
    }
    return (NULL);
}
/**
 * @brief Handle griswald rotating banner
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_griswald(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	relay(me->name, RELAY_NAME::GRISWALD, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::G_LIGHTS, RELAY_STATE::RELAY_OFF);
	sem_clear(&me->sem);
	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "Griswald: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}
#ifdef LOW_NOISE
	if (LowNoiseActive)
	    continue;
#endif // LOW_NOISE
	relay(me->name, RELAY_NAME::GRISWALD, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::G_LIGHTS, RELAY_STATE::RELAY_ON);
	sleep(XING_WAIT);
    }
    return (NULL);
}

/**
 * @brief Handle the track car indicator
 *
 * Signal rests on off.   Button press turns on
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_car(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	sem_clear(&me->sem);

#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_MODE::SIGNAL_NORMAL) {
#else // LOW_NOISE
	if (true) {
#endif // LOW_NOISE
	    relay(me->name, RELAY_NAME::TS_LEFT, RELAY_STATE::RELAY_OFF);
	    relay(me->name, RELAY_NAME::TS_RIGHT, RELAY_STATE::RELAY_OFF);
	    relay(me->name, RELAY_NAME::DOTS, RELAY_STATE::RELAY_OFF);
	    relay(me->name, RELAY_NAME::WHITE, RELAY_STATE::RELAY_OFF);
	}

	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "car: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Train runs from right to left
	// First we have no train
	relay(me->name, RELAY_NAME::TS_RIGHT, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::TS_LEFT,  RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::DOTS,     RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::WHITE,    RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, CAR_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Train has reached the track car indicator (white light)
	relay(me->name, RELAY_NAME::WHITE, RELAY_STATE::RELAY_OFF);

	sem_wait_time(&me->sem, CAR_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Train has reached the dots 
	relay(me->name, RELAY_NAME::WHITE, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::DOTS, RELAY_STATE::RELAY_OFF);

	sem_wait_time(&me->sem, CAR_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Train has reached the first semaphore
	relay(me->name, RELAY_NAME::DOTS, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::TS_RIGHT, RELAY_STATE::RELAY_OFF);

	sem_wait_time(&me->sem, CAR_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Train has reached the second semaphore
	relay(me->name, RELAY_NAME::TS_RIGHT, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::TS_LEFT, RELAY_STATE::RELAY_OFF);

	sem_wait_time(&me->sem, CAR_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Now we turn things off because the demo is done
	relay(me->name, RELAY_NAME::TS_LEFT, RELAY_STATE::RELAY_OFF);

    }
    return (NULL);
}
#ifdef LOW_NOISE
/**
 * @brief Start low noise mode
 */
static void LowNoiseStart() 
{
    signal_mode = SIGNAL_LOW_NOISE;
    static const char* const NAME = "LowNoiseStart";	// Our name

    relay(NAME, RELAY_NAME::WHITE,     RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::DOTS,      RELAY_STATE::RELAY_ON);

    relay(NAME, RELAY_NAME::TS_LEFT,   RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::TS_RIGHT,  RELAY_STATE::RELAY_ON);

    relay(NAME, RELAY_NAME::R3_RED,    RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::R3_GREEN,  RELAY_STATE::RELAY_ON);

    relay(NAME, RELAY_NAME::GRISWALD,  RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::G_LIGHTS,  RELAY_STATE::RELAY_OFF);
}
/**
 * @brief Move the signals for low noise
 */
static void LowNoiseStop() 
{
    static const char* const NAME = "LowNoiseStop";	// Our name

    // At white light, turn it off
    relay(NAME, RELAY_NAME::WHITE, RELAY_STATE::RELAY_OFF);
    sleep(NOISE_WAIT);

    // Train runs from right to left (it just made the track car lights)
    relay(NAME, RELAY_NAME::WHITE, RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::DOTS,  RELAY_STATE::RELAY_OFF);
    sleep(NOISE_WAIT);

    // Train is now as the right semaphore
    relay(NAME, RELAY_NAME::DOTS,     RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::TS_RIGHT, RELAY_STATE::RELAY_OFF);
    sleep(NOISE_WAIT);

    // Car is at the left semaphore
    relay(NAME, RELAY_NAME::TS_RIGHT,  RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::TS_LEFT, RELAY_STATE::RELAY_OFF);
    sleep(NOISE_WAIT);

    // Car is clear of the car indicators, now at big 3 color
    relay(NAME, RELAY_NAME::TS_LEFT,   RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::R3_RED,    RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::R3_GREEN,  RELAY_STATE::RELAY_OFF);
    sleep(NOISE_WAIT);


    // One Past big three color 
    // Past big three color / at griswold
    relay(NAME, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::R3_RED,    RELAY_STATE::RELAY_OFF);

    relay(NAME, RELAY_NAME::GRISWALD, RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::G_LIGHTS, RELAY_STATE::RELAY_ON);
    sleep(NOISE_WAIT);

    // Past griswold (everybody to return to demo mode)
    relay(NAME, RELAY_NAME::WHITE,     RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::DOTS,      RELAY_STATE::RELAY_OFF);

    relay(NAME, RELAY_NAME::TS_LEFT,   RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::TS_RIGHT,  RELAY_STATE::RELAY_OFF);

    relay(NAME, RELAY_NAME::R3_RED,    RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_OFF);
    relay(NAME, RELAY_NAME::R3_GREEN,  RELAY_STATE::RELAY_OFF);

    relay(NAME, RELAY_NAME::GRISWALD, RELAY_STATE::RELAY_ON);
    relay(NAME, RELAY_NAME::G_LIGHTS, RELAY_STATE::RELAY_OFF);
    LowNoiseActive = false;
    signal_mode = SIGNAL_MODE::SIGNAL_NORMAL;
}
#endif // LOW_NOISE
/**
 * @brief Set the relay state for vlb or tall to the given state
 *
 * @param current_state The current state (updated)
 * @param wanted_state  Where we want to be
 * @param name Name of the signal
 * @param relays The list of relays to set
 */
static void set_state(RELAY_STATE current_state[3],
	const RELAY_STATE wanted_state[3],
	const char* const name,
	const RELAY_NAME relays[3])
{
    for (unsigned int i = 0; i < 3; ++i) {
	if (current_state[i] != wanted_state[i]) {
	    relay(name, relays[i], wanted_state[i]);
	    current_state[i] = wanted_state[i];
	}
    }
}
/**
 * @brief VLB and tall lights
 *
 * Signal rests on "all off"
 * 	Button press moves to red -> yellow -> green -> all off
 * 	Button press during this sequence advances to the next state
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_c3(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    relay(me->name, RELAY_NAME::VLB_RED,    RELAY_STATE::RELAY_OFF);
    relay(me->name, RELAY_NAME::VLB_YELLOW, RELAY_STATE::RELAY_OFF);
    relay(me->name, RELAY_NAME::VLB_GREEN,  RELAY_STATE::RELAY_OFF);
    relay(me->name, RELAY_NAME::T_RED,      RELAY_STATE::RELAY_OFF);
    relay(me->name, RELAY_NAME::T_YELLOW,   RELAY_STATE::RELAY_OFF);
    relay(me->name, RELAY_NAME::T_GREEN,    RELAY_STATE::RELAY_OFF);

#define RON  RELAY_STATE::RELAY_ON	// Shorthand for below table
#define ROFF RELAY_STATE::RELAY_OFF	// Shorthand for below table

    // What we want the two signals to look like
    struct relay_state {
	RELAY_STATE tall_color[3];	// RYG colors tall light
	RELAY_STATE vlb_color[3];	// RYG colors VLB light
    };
#define RED_INDEX 0	// Red index
#define YELLOW_INDEX 1	// Yellow index
#define GREEN_INDEX 2	// Green index

#define N_STATES 5	// Number of states in table
    static const struct relay_state state_list[] = {
	{{ROFF, ROFF, RON }, {ROFF, ROFF, RON }},	// No train: GREEN,  GREEN
	{{RON , ROFF, ROFF}, {ROFF, ROFF, RON }},	// Train 1:  RED,    GREEN
	{{ROFF, RON , ROFF}, {RON , ROFF, ROFF}},	// Train 2:  YELLOW, RED
	{{ROFF, ROFF, RON }, {ROFF, RON , ROFF}},	// Train 3:  GREEN,  YELLOW
	{{ROFF, ROFF, RON }, {ROFF, ROFF, RON }},	// Train 4:  GREEN,  GREEN
    };
    // The relay list for the Tall signal
    static const RELAY_NAME TALL_RELAYS[3] =  {
		    RELAY_NAME::T_RED, 
		    RELAY_NAME::T_YELLOW, 
		    RELAY_NAME::T_GREEN};

    // The relay list for the VLB signal
    static const RELAY_NAME VLB_RELAYS[3] =  {
		    RELAY_NAME::VLB_RED, 
		    RELAY_NAME::VLB_YELLOW, 
		    RELAY_NAME::VLB_GREEN};

    while (true) {
	sem_clear(&me->sem);
	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "car: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}

	struct relay_state current_state = {{ROFF, ROFF, ROFF}, {ROFF, ROFF, ROFF}};

	for (unsigned int i = 0; i < N_STATES; ++i) {
	    set_state(current_state.tall_color,
		    state_list[i].tall_color,
		    me->name, 
		    TALL_RELAYS);

	    set_state(current_state.vlb_color,
		    state_list[i].vlb_color,
		    me->name, 
		    VLB_RELAYS);
	    sleep(C3_WAIT);
	}

    }
    return (NULL);
}
/**
 * @brief Handle the big round 3 color light
 *
 * Signal rests on "all off"
 * 	Button press moves to red -> yellow -> green -> all off
 * 	Button press during this sequence advances to the next state
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_round(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	sem_clear(&me->sem);

	if (signal_mode == SIGNAL_MODE::SIGNAL_NORMAL) {
	    relay(me->name, RELAY_NAME::R3_RED,    RELAY_STATE::RELAY_OFF);
	    relay(me->name, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_OFF);
	    relay(me->name, RELAY_NAME::R3_GREEN,  RELAY_STATE::RELAY_OFF);
	}

	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "c3: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Display red
	relay(me->name, RELAY_NAME::R3_RED, RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, C3_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Display yellow
	relay(me->name, RELAY_NAME::R3_RED, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, C3_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE

	// Display green
	relay(me->name, RELAY_NAME::R3_YELLOW, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::R3_GREEN, RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, C3_WAIT);
#ifdef LOW_NOISE
	if (signal_mode == SIGNAL_LOW_NOISE) continue;
#endif // LOW_NOISE
    }
    return (NULL);
}
/**
 * @brief Handle the four white light signal
 *
 * Signal rests on "Yellow"
 * 	Button press moves to red -> yellow -> green -> yellow
 * 	Button press during this sequence advances to the next state
 *
 * @param me_v Pointer to the information for this handler
 * @return Never returns (thread runs forever)
 */
static void* handle_w4(void* me_v) 
{
    // Pointer to the information for the
    struct handler_info* me = reinterpret_cast<struct handler_info*>(me_v);
    
    while (true) {
	sem_clear(&me->sem);

	// TODO Move up the common
	// TODO: Make the common come on if any button pushed for 1 hour
	relay(me->name, RELAY_NAME::W3_COMMON, RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::W3_RED,    RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::W3_YELLOW, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::W3_GREEN,  RELAY_STATE::RELAY_OFF);

	if (sem_wait(&me->sem) != 0) {
	    if (errno == EAGAIN)
		continue;
	    syslog(LOG_ERR, "w4: ERROR: Semaphore failed -- abort ");
	    exit(8);
	}

	// Display red
	relay(me->name, RELAY_NAME::W3_RED,    RELAY_STATE::RELAY_ON);
	relay(me->name, RELAY_NAME::W3_YELLOW, RELAY_STATE::RELAY_OFF);

	sem_wait_time(&me->sem, W3_WAIT);

	// Display yellow
	relay(me->name, RELAY_NAME::W3_RED,    RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::W3_YELLOW, RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, W3_WAIT);

	// Display green
	relay(me->name, RELAY_NAME::W3_YELLOW, RELAY_STATE::RELAY_OFF);
	relay(me->name, RELAY_NAME::W3_GREEN,  RELAY_STATE::RELAY_ON);

	sem_wait_time(&me->sem, W3_WAIT);
    }
    return (NULL);
}
    
/**
 * @brief Turn on all lamps.
 */
static void lamp_test(void)
{
    relay("lamp_test", RELAY_NAME::H2,          RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::W3_RED,      RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::W3_YELLOW,   RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::W3_GREEN,    RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::R3_RED,      RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::R3_YELLOW,   RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::R3_GREEN,    RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::TS_LEFT,     RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::TS_RIGHT,    RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::DOTS,        RELAY_STATE::RELAY_ON);
    relay("lamp_test", RELAY_NAME::WHITE,       RELAY_STATE::RELAY_ON);
}

/**
 * @brief Push a button
 *
 * @param button The button to push
 * @return Result of the push
 */
static std::string do_button(const char button)
{
    if ((static_cast<BUTTONS>(button) >= FIRST_BUTTON) && (static_cast<BUTTONS>(button) <= LAST_BUTTON))
	log_button(button);

    // TODO: Update for new buttons
    switch (static_cast<BUTTONS>(button)) {
	case BUTTONS::H2:
	    return (push(HANDLER_ID::HANDLE_H2));
	case BUTTONS::W4:
	    return (push(HANDLER_ID::HANDLE_W4));
	case BUTTONS::ARM:
	    return (push(HANDLER_ID::HANDLE_ARM));
	case BUTTONS::SOUTH:
	    return (push(HANDLER_ID::HANDLE_C3));
	case BUTTONS::LWW:
	    return (push(HANDLER_ID::HANDLE_LWW));
	case BUTTONS::BELL:
	    return (push(HANDLER_ID::HANDLE_BELL));
	case BUTTONS::UWW:
	    return (push(HANDLER_ID::HANDLE_UWW));
	case BUTTONS::GRISWALD:
	    return (push(HANDLER_ID::HANDLE_GRISWALD));
	case BUTTONS::BIG_ROUND:
	    return (push(HANDLER_ID::HANDLE_ROUND));
	case BUTTONS::TRACK_SEMAPHORE:
	    return (push(HANDLER_ID::HANDLE_CAR));
	default:
	    return ("Unknown button");
    }
}

/**
 * @brief Report the state of the silent switch
 *
 * garden owns the GPIO line, so other programs (silent_switch) ask us
 * for it with the 'g' command.
 *
 * @return "Silent is on" or "Silent is off"
 */
static std::string silent_status(void)
{
    return (get_silent() == GPIO_STATE::GPIO_ON ? "Silent is on" : "Silent is off");
}

/**
 * @brief Print the status of each relay and input
 *
 * @return Status report (relay status is still TBD)
 */
static std::string status(void)
{
    std::ostringstream result;	// Result of the status
#ifdef QQQ
    static const char* names[] = {
#define D(x,y,z,q) y
	RELAY_LIST
#undef D
    };

    for (int i = 0; i <= LAST_RELAY; ++i) {
	result << "Relay " << i << ":[" << names[i] << "] state " <<
		relay_status(static_cast<enum RELAY_NAME>(i)) << std::endl;
    }
#else // QQQ
    result << "Relays: TBD" << std::endl;
#endif // QQQ
       // @TODO: Fix me
    result << "QQQ SILENT_SWITCH" << ": " << silent_status() << std::endl;
#ifdef LOW_NOISE
    result << SWITCH_LOW_NOISE << ": Low noise switch " <<
	(LowNoiseGPIO.Get() ? "on" : "off") << std::endl;
#endif // LOW_NOISE
    return (result.str());
}

/**
 * @brief Return the IP address of the interface wlan0
 *
 * @return The IP address as a dotted string
 */
static std::string get_ip_address(void)
{
    int fd;		// FD of the interface
    struct ifreq ifr;	// Interface information

    fd = socket(AF_INET, SOCK_DGRAM, 0);

    /* I want to get an IPv4 IP address */
    ifr.ifr_addr.sa_family = AF_INET;

    /* I want IP address attached to "eth0" */
    strncpy(ifr.ifr_name, "wlan0", IFNAMSIZ-1);

    ioctl(fd, SIOCGIFADDR, &ifr);

    close(fd);

    /* return result */
    return (inet_ntoa((reinterpret_cast<struct sockaddr_in *>(&ifr.ifr_addr)->sin_addr)));
}
/**
 * @brief Process a command
 *
 * @param cmd The command line (first character is the command)
 * @return Result of the command, sent back to the user
 */
static std::string do_cmd(const char* const cmd)
{
    switch (cmd[0]) {
	case 'r':
	    OrigRelay::RelayReset();
	    RelayStatusReset(OrigRelay::Relay);
	    return ("OK");
	case 'i':
	    return(get_ip_address() + "\n");
	case 't':
	    lamp_test();
	    return ("OK");
	case 'l': {
	    std::ostringstream result;	// List of buttons
	    for (unsigned int i = 0; BUTTON_NAMES[i] != nullptr; ++i) {
		result << i << ": " << BUTTON_NAMES[i] << '\n';
	    }
	    return (result.str());
	}
	case 'b':
	    return (do_button(cmd[1]));
	case 's':
	    return (status());
	case 'g':
	    return (silent_status());
	default:
	    return (
		    "s -- Status\n"
		    "g -- Silent switch status\n"
		    "r -- reset\n"
		    "i -- IP addr -- to console\n"
		    "t -- lamp test\n"
		    "l -- List buttons\n"
		    "b<x> -- Push button x\n"
		    "x -- Exit\n");
    }
    // Can never reach here
    abort();
}
/**
 * @brief Process the command line
 */
static void cmd_line(void)
{
    while (1) {
	std::cout << "Cmd> " << std::flush;

	std::string cmd;	// Command input
	std::getline(std::cin, cmd);

	// Process command, get result
	std::string result = do_cmd(cmd.c_str());
	std::cout << result << std::endl;
    }
}
/**
 * @brief Tell someone how to use the thing
 */
static void usage(void)
{
    std::cout << "Usage is garden [-v] [-c] [-d] [-s] " << std::endl;
    std::cout << "       -v Verbose " << std::endl;
    std::cout << "       -c Log to stderr and syslog " << std::endl;
    std::cout << "       -d debug " << std::endl;
    std::cout << "       -s Simulate relays " << std::endl;
    exit(8);
}


/**
 * @brief Process the commands on a socket
 *
 * @param x_client_id The socket we are working on (fd cast to a pointer)
 * @return Never returns; the thread exits with pthread_exit()
 */
static void* cmd_socket(void* x_client_id)
{
    // The FD to read as a fd
    int client_fd = reinterpret_cast<long int>(x_client_id);
    while (true) {
	// The command prompt
	static const char PROMPT[] = "Cmd> ";
	write(client_fd, PROMPT , sizeof(PROMPT)-1);

	char buf[50];	// Buffer containing the line we ared

	// Read the command, leaving room for the terminating null
	ssize_t read_size = read(client_fd, buf, sizeof(buf)-1);
	if (read_size <= 0) {
	    syslog(LOG_INFO, "Command process %ld exited", pthread_self());
	    close(client_fd);
	    pthread_exit(0);
	}
	buf[read_size] = '\0';
	if (buf[0] == 'x') {
	    close(client_fd);
	    pthread_exit(0);
	}

	// Execute the command
	std::string result = do_cmd(buf);

	result += '\n';
	if (write(client_fd, result.c_str(), result.length()) != 
		static_cast<ssize_t>(result.length())) {
	    syslog(LOG_INFO, "Command process %ld exited when writing result", 
		    pthread_self());
	    close(client_fd);
	    pthread_exit(0);
	}
    }
}

/// The socket that controls this program
static const char* const socket_path = "/tmp/garden.control";
/**
 * @brief Create a socket and a thread to listen to it
 *
 * @return Never returns normally
 */
static void* start_socket(void*)
{
    struct sockaddr_un addr;	// The address of the socket

    // Open the socket for this process
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
	std::cerr  << "ERROR: Could not create control socket" << std::endl;
	exit(EXIT_FAILURE);
    }

    // Initialize the address
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path)-1);
    unlink(socket_path);

    if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) == -1) {
	syslog(LOG_ERR, "ERROR: Could not bind to socket.  Command processor stopped");
	pthread_exit(0);
    }
    fchmod(fd, 0660);
    chmod(socket_path, 0660);

    // Listen to dhe data for the socket 
    if (listen(fd, 5) == -1) {
	syslog(LOG_ERR, "ERROR: Could not listen to socket.  Command processor stopped");
	pthread_exit(0);
    }

    while (1) {
	// The FD for the client socket
	int client_fd = accept(fd, NULL, NULL);
	if (client_fd < 0) {
	    syslog(LOG_ERR, "ERROR: Accept failed.  Stopping command line processing");
	    pthread_exit(0);
	}
        pthread_t client_id;	// ID of the client we have
	if (pthread_create(&client_id, NULL, cmd_socket, 
		reinterpret_cast<void*>(client_fd))) {
	    syslog(LOG_ERR, "pthread_create failed -- abort");
	    pthread_exit(0);
	}

    }
    return (0);
}

/**
 * @brief Dump all input from a fd
 *
 * @param fd FD to drain
 */
static void drain(const int fd) 
{
    // Poll structure so we can get the input
    struct pollfd fds[] = {
	{fd, POLLIN, 0}
    };

    // Loop till no more input
    while (1) {
	if (poll(fds, 1, 0) != 1) {
	    return;
	}
	char input[2];	// Input from the socket

	ssize_t read_size = read(fd, input, 1);
	if (read_size == 0) {
	    syslog(LOG_ERR, "EOF while attempting to drain input");
	    return;
	}
	if (read_size != 1) {
	    syslog(LOG_ERR, "Read erro while draining");
	    exit(EXIT_FAILURE);
	}
    }
}
/**
 * @brief Read the input device and control the relays
 *
 * @return Never returns
 */
static void* input_thread(void*)
{
    mkfifo(INPUT_PIPE, 0666);
    chmod(INPUT_PIPE, 0666);

    // Open the socket for this process
    int fd = open(INPUT_PIPE, O_RDWR);
    if (fd < 0) {
	syslog(LOG_ERR, "ERROR: Could not open input pipe");
	exit(EXIT_FAILURE);
    }
    drain(fd);
    while (1) {
	char input[2];	// Input from the socket

	// Read one character from input, get size
	ssize_t read_size = read(fd, input, 1);
        if (read_size == 0) {
	    syslog(LOG_ERR, "ERROR: EOF seen on input pipe");
	    exit(EXIT_FAILURE);
        }
	if (read_size != 1) {
	    syslog(LOG_ERR, "ERROR: Read error on input pipe");
	    exit(EXIT_FAILURE);
	}
	char& ch = input[0];	// Get the character in a nice variable
	syslog(LOG_NOTICE, "Input character %c", ch);

	if ((static_cast<BUTTONS>(ch) >= FIRST_BUTTON) && (static_cast<BUTTONS>(ch) <= LAST_BUTTON)) {
	    log_button(ch);
	    // Map the button to what need to be used
	    HANDLER_ID handler_index = button_handler_map[ch - '0'];

	    if (handler_index < HANDLER_ID::HANDLE_LAST) {
		if (sem_post(&handler_array[static_cast<unsigned int>(handler_index)].sem) == -1) {
		    syslog(LOG_ERR, "ERROR: sem_post failed -- abort");
		    exit(EXIT_FAILURE);
		}
	    }
	} else {
	    syslog(LOG_INFO, "Bad input character %c", input[0]);
	}
    }
}

/**
 * @brief Start the relays, the command socket, the input thread and
 * 	one thread per signal handler.
 *
 * @param argc Number of arguments
 * @param argv The arguments (see usage())
 * @return Never returns normally
 */
int main(int argc, char *argv[])
{
    try {
	bool stdout_log = false;	// Send log messages to stdout
	//	-- v verbose
	//	-- c log to stdout
	//	-- d Debug -- stay in foreground
	//	-- s Simulate relays
	int opt;	// Option we are looking
	while ((opt = getopt(argc, argv, "vcds")) != -1) {
	    switch (opt) {
		case 'v':
		    OrigRelay::Verbose = true;
		    Saint1.Verbose = true;
		    Saint2.Verbose = true;
		    break;
		case 'c':
		    stdout_log = true;
		    break;
		case 'd':
		    debug = true;
		    break;
		case 's':
		    OrigRelay::Simulate = true;
		    Saint1.Simulate = true;
		    Saint2.Simulate = true;
		    break;
		default: /* '?' */
		    usage();
	    }
	}

	if (optind < argc) {
	    std::cerr << "Extra arguements on the command line" << std::endl;
	    exit(EXIT_FAILURE);
	}

	// Open up the syslog system
	openlog("garden", stdout_log ? LOG_PERROR : 0, LOG_USER); 

	// Status memory for the status program
	Status = StatusCreate();
	RelayStatusInit(Status != nullptr ? Status->RelayStatus : nullptr);

	OrigRelay::RelaySetup();
	Saint1.Init();
	Saint2.Init();

	// The silence switch must be opened before any handler calls
	// GPin(GPIO_ENUM::SILENT_SWITCH).Get(), or Get() dereferences a null request.
	try {
	    GPin(GPIO_ENUM::SILENT_SWITCH).OpenInput(true, true);	// Pull-up, shorted to ground = silent
	}
	catch (std::exception& error) {
	    syslog(LOG_ERR, "Unable to open silence switch %s: %s -- abort",
		    GInfo(GPIO_ENUM::SILENT_SWITCH).PinName, error.what());
	    exit(8);
	}
#ifdef LOW_NOISE
	try {
	    LowNoiseGPIO.OpenInput();
	}
	catch (std::exception& error) {
	    syslog(LOG_ERR, "Unable to open low noise switch %s: %s -- abort",
		    SWITCH_LOW_NOISE, error.what());
	    exit(8);
	}
#endif // LOW_NOISE

	pthread_t switch_id;	// ID of the switch status thread
	if (pthread_create(&switch_id, NULL, switch_thread, NULL)) {
	    syslog(LOG_ERR, "pthread_create failed for switch thread -- abort");
	    exit(8);
	}

	pthread_t socket_id;	// ID number of the handler
	if (pthread_create(&socket_id, NULL, start_socket, NULL)) {
	    syslog(LOG_ERR, "pthread_create failed -- abort");
	    exit(8);
	}
	pthread_t input_id;	// ID number of the handler
	if (pthread_create(&input_id, NULL, input_thread, NULL)) {
	    syslog(LOG_ERR, "pthread_create failed for input thread-- abort");
	    exit(8);
	}

	// Loop through each handler and start it
	for(int id = static_cast<int>(HANDLE_FIRST); 
		id < static_cast<int>(HANDLER_ID::HANDLE_LAST); 
		++id) {
	    if (sem_init(&handler_array[id].sem, 0, 0) == -1) {
		syslog(LOG_ERR, "sem_init failed -- abort");
		exit(8);
	    }

	    pthread_t handler_id;	// ID number of the handler
	    if (pthread_create(&handler_id, NULL, handler_array[id].funct, &handler_array[id])) {
		syslog(LOG_ERR, "pthread_create failed -- abort");
		exit(8);
	    }
	}
#if 0
	if (!debug) {
	    daemon(true, false);	// Turn into a daemon
	}
#endif

	// Do we need to start a command line interface?
	if (debug) {
	    cmd_line();
	} else {
	    while (1) {
		sleep(9999);
	    }
	}
	exit(0);
    }
    catch (RelayError& error) {
	std::cout << "Relay exception: " << error.error << std::endl;
	exit(8);
    }
}
