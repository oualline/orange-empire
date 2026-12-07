#ifndef __RELAY__H__
#define __RELAY__H__
#ifndef RELAY_ACME
#include "saint-relay.h"
#endif // RELAY_ACME

/**
 * @brief Relay definitions shared by the garden, ACME and giant projects
 *
 * This program is used in three different projects with their own
 * set of relays.  Rather than use a configuation file, we decided
 * to use \#ifdef.  The three \#ifdef are:
 *
 * - RELAY_GARDEN -- signal garden
 * - RELAY_ACME -- Acme traffic signal
 * - GIANT_RELAYS -- Rail giants
 */


/**
 * @brief On/off state
 *
 * @note this is made a enum class so we don't have to worry
 * about mapping things like true/false to on/off state.
 * The class makes things obvous.
 */
enum class RELAY_STATE {RELAY_OFF, RELAY_ON};
enum class RELAY_NAME;

#ifdef RELAY_ACME
#include "gpio-relay.h"
#endif // RELAY_ACME

#ifdef RELAY_GARDEN
#include "saint-relay.h"
#include "orig-relay.h"
extern class Saint Saint1;	///< First saint relay
extern class Saint Saint2;	///< Second saint relay
#endif // RELAY_GARDEN


/**
 * @brief Except thrown when an error occurs
 *
 * All it does is contain a string which explains the error
 */
class RelayError: public std::exception {
    public:
	const std::string error;	///< Error message
    public:
	/**
	 * @brief Create an error
	 * @param _error Message explaining the error
	 */
	explicit RelayError(const char* const _error):error(_error) {};
	RelayError(const RelayError&) = default;	///< Copy constructor
	RelayError(RelayError&&) = default;		///< Move constructor
	~RelayError() = default;			///< Destructor
	/// Copy assignment @return *this
	RelayError& operator = (const RelayError&) = default;
	/// Move assignment @return *this
	RelayError& operator = (RelayError&&) = default;

	/**
	 * @brief Get the error message
	 * @return The error message
	 */
	const char* what(void) const _GLIBCXX_TXN_SAFE_DYN _GLIBCXX_NOTHROW {
	    return (error.c_str());
	}
};

#ifdef RELAY_GARDEN
/**
 * @brief List of all relays: D(name, description, command char, function, module id)
 *
 * Cute trick to generate relay data in a variety of different ways.
 * Define D() to pick out the fields you need, then expand RELAY_LIST.
 */
#define RELAY_LIST 	                                                           \
    D(R3_RED,     "a) 3 Round Red",            'a', OrigRelay::Relay, 0), /* [0] Original */   \
    D(R3_YELLOW,  "b) 3 Round Yellow",         'b', OrigRelay::Relay, 1), /* [1] Original */   \
    D(R3_GREEN,   "c) 3 Round Green",          'c', OrigRelay::Relay, 2), /* [2] Original */   \
    D(TS_LEFT,    "d) Track Semaphore Left",   'd', OrigRelay::Relay, 3), /* [3] Original */   \
    D(TS_RIGHT,   "e) Track Semaphore Right",  'e', OrigRelay::Relay, 4), /* [4] Original */   \
    D(DOTS,       "f) Dots",                   'f', OrigRelay::Relay, 5), /* [5] Original */   \
    D(G_LIGHTS,   "g) Griswold Lights",        'g', OrigRelay::Relay, 6), /* [6] Original */   \
    D(WHITE,      "h) White",                  'h', OrigRelay::Relay, 7), /* [7] Original */   \
    D(VLB_GREEN,  "i) VLB Green",              'i', OrigRelay::Relay, 8), /* [8] Original */   \
    D(VLB_YELLOW, "j) VLB Yellow",             'j', OrigRelay::Relay, 9), /* [9] Original */   \
    D(OPEN_K,     "k) Open",                   'k', OrigRelay::Relay, 10), /* [10] Original */ \
    D(VLB_RED,    "l) VLB Red",                'l', OrigRelay::Relay, 11), /* [11] Original */ \
    D(T_GREEN,    "m) Tall Green",             'm', OrigRelay::Relay, 12), /* [14] Original */ \
    D(T_YELLOW,   "n) Tall Yellow",            'n', OrigRelay::Relay, 13), /* [13] Original */ \
    D(T_RED,      "o) Tall Red",               'o', OrigRelay::Relay, 14), /* [14] Original */ \
    D(H2,         "p) H2",                     'p', OrigRelay::Relay, 15), /* [15] Original */ \
                                                                                   \
    D(W3_COMMON, "1) 3W Common", '1', Saint2Relay, 1), /* [5] 3W Common */              \
    D(SAINT_1_2, "2) Saint 1.2", '2', Saint2Relay, 2), /* [2] TODO: Saint */            \
    D(SAINT_1_3, "3) Saint 1.3", '3', Saint2Relay, 3), /* [3] TODO: Saint */            \
    D(SAINT_1_4, "4) Saint 1.4", '4', Saint2Relay, 4), /* [4] TODO: Saint */            \
    D(SAINT_1_5, "5) Dead",      '5', Saint2Relay, 5), /* [5] Dead */                   \
    D(W3_RED,    "6) 3W Red",    '6', Saint2Relay, 6), /* [6] 3W Red */                 \
    D(W3_YELLOW, "7) 3W Yellow", '7', Saint2Relay, 7), /* [7] 3W Yellow */              \
    D(W3_GREEN,  "8) 3W Green",  '8', Saint2Relay, 8), /* [8] 3W Green */               \
                                                                                   \
    D(LWW,        "A) LWW",       'A', Saint1Relay, 1), /* [1] Lower wig wag */         \
    D(BELL,       "B) BELL",      'B', Saint1Relay, 2), /* [2] Xing bel */              \
    D(GRISWALD,   "C) Griswald",  'C', Saint1Relay, 3), /* [3] Griswald */              \
    D(UWW,        "D) UWW",       'D', Saint1Relay, 4), /* [4] Upper wig wag */         \
    D(SAINT_2_5,  "E)Sait 2.5",   'E', Saint1Relay, 5), /* [5] TODO: Saint */           \
    D(XING_ARM,   "F)Xing Arm",   'F', Saint1Relay, 6), /* [6] xing arm */              \
    D(XING_LIGHT, "G)Xing Light", 'G', Saint1Relay, 7), /* [7] xing light */            \
    D(XING_BELL,  "H)Xing Bell",  'H', Saint1Relay, 8), /* [8] xing bell */             \

#define LAST_RELAY XING_BELL	///< Last relay in the list

typedef const unsigned int RelayModuleId;	///< How we identify a relay
#define RELAY_NONE   99	///< A relay id for no relay

#endif // RELAY_GARDEN

/*
 * ACME Relay mapping
 *
 * SSR Solid state relay number (Dir=directional relay)
 * GPIO Gpio pin as marked on hat
 * Header Acme header number / Mot=motor relay
 * Usage  What it's used for
 *
 * SSR	GPIO	Header	Usage
 * S11	io26	Mot 	H1/m
 * S12	io12	Fold	H1/4
 * S13	io22	Green	H1/6	
 * S14	io21	Bell	H1/7
 * S15	io27	Yellow	H1/8
 * S16	io13	Red	H1/9	
 * Dir	io17	Dir	H1/d
 *
 * S21	io16	Red	H2/9 	-- 25/6
 * S22	io6	Yellow	H2/8
 * S23	io5	Bell	H2/7 
 * S24	io25	Green	H2/6 	-- 16/27
 * S25	io24	Fold	H2/4
 * S26	io19	Motor   H2/m
 * Dir	io23	Direction H2/d
 *
 * Lights on board
 *  V  0  x  x  x  14 b  b (14=blue)
 *  V  B  B  5  6  21 22 x
 *  R  4  3  x  x  26 27 24
 *  R  B  B  x  2  29 23 25
 */
#ifdef RELAY_ACME
#define RELAY_LIST                                                                         \
    D(H1_MOTOR_POWER, "m) H1: Motor Power", 'm', GpioRelay::Relay, "GPIO26"),  /*[0] H1/m Motor Power     */ \
    D(H1_MOTOR_DIR,   "d) H1: Motor Dir.",  'd', GpioRelay::Relay, "GPIO17"),  /*[1] H1/d Motor Direction */ \
    D(H1_FOLD,        "f) H1: Fold",        'f', GpioRelay::Relay, "GPIO12"),  /*[2] H1/4: Fold           */ \
    D(H1_GREEN,       "g) H1: Green",       'g', GpioRelay::Relay, "GPIO13"),  /*[3] H1/6: Green          */ \
    D(H1_YELLOW,      "y) H1: Yellow",      'y', GpioRelay::Relay, "GPIO27"),  /*[4] H1/8: Yellow         */ \
    D(H1_RED,         "r) H1: Red",         'r', GpioRelay::Relay, "GPIO22"),  /*[5] H1/9: Red            */ \
    D(H1_BELL,        "b) H1: Bell",        'b', GpioRelay::Relay, "GPIO21"),  /*[6] H1/7: Bell           */ \
                                                                                           \
                                                                                           \
    D(H2_MOTOR_POWER, "M) H2: Motor Power", 'M', GpioRelay::Relay, "GPIO19"),  /* H2/d: Motor Power   */     \
    D(H2_MOTOR_DIR,   "D) H2: Motor Dir.",  'D', GpioRelay::Relay, "GPIO23"),  /* H2/m: Motor Dir     */     \
    D(H2_FOLD,        "F) H2: Fold",        'F', GpioRelay::Relay, "GPIO24"),  /* H2/4: Fold          */     \
    D(H2_GREEN,       "G) H2: Green",       'G', GpioRelay::Relay, "GPIO25"),  /* H2/6: Green         */     \
    D(H2_YELLOW,      "Y) H2: Yellow",      'Y', GpioRelay::Relay, "GPIO6"),   /* H2/9: Yellow        */     \
    D(H2_RED,         "R) H2: Red",         'R', GpioRelay::Relay, "GPIO16"),  /* H2/8: Red           */     \
    D(H2_BELL,        "B) H2: Bell",        'B', GpioRelay::Relay, "GPIO5"),   /* H2/7: Bell          */ 

#define LAST_RELAY H2_BELL	///< Last relay in the list

#define RELAY_NONE   nullptr	///< A relay id for no relay
typedef const char* const RelayModuleId;	///< How we identify a relay

#endif // RELAY_ACME

/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/
/*------------------------------------------------------*/

#ifdef GIANT_RELAYS
#define RELAY_LIST 	                                                          \
    D(UPPER_SEMAPHORE, "Upper Semaphore"),		/* [0] Upper Semaphore */ \
    D(LOWER_SEMAPHORE, "Lower Semaphore"),		/* [1] Lower Semaphore */ \

#endif // GIANT_RELAYS

/// Relay assignments
enum class RELAY_NAME {
#define D(P1, P2, P3, P4, P5) P1	///< Pick the relay name out of RELAY_LIST
    RELAY_LIST
#undef D
};

/// Function to call to turn a realy on or off
typedef void RelayFunct(const char* const ThreadName, RelayModuleId ModuleId, const RELAY_STATE OnOff);
/**
 * @brief Information and how to use a single relay
 */
struct RelayInfoStruct {
    const char* const name;	///< Name of the relay
    const char RelayChar;	///< Character id of the device
    RelayFunct* FunctPtr;	///< Relay on/off command
    RelayModuleId ModuleId;	///< Id given to the module
};
/// Information about the various relays
extern struct RelayInfoStruct RelayInfo[];

struct RelayStatus;	// Defined in status.h

/**
 * @brief Tell the relay module where to record relay states
 *
 * All relays are marked off.
 *
 * @param Status The RelayStatus array in shared memory (nullptr = don't record)
 */
extern void RelayStatusInit(struct RelayStatus* const Status);
/**
 * @brief Mark relays off in the status array after a reset
 *
 * @param Which Only mark the relays driven by this function (nullptr = all)
 */
extern void RelayStatusReset(RelayFunct* const Which = nullptr);
/**
 * @brief Turn a relay on or off and record the new state
 *
 * @param ThreadName Name of who is doing this
 * @param Relay The relay to change
 * @param State The state to change it to
 */
extern void SetRelay(const char* const ThreadName, const RELAY_NAME Relay, const RELAY_STATE State);
#endif // __RELAY_H__
