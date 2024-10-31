#ifndef __RELAY__H__
#define __RELAY__H__
#ifndef RELAY_ACME
#include "saint-relay.h"
#endif // RELAY_ACME

/*
 * This program is used in three different projects with their own
 * set of relays.  Rather than use a configuation file, we decided
 * to use #ifdef.  The three #ifdef are:
 *
 * 	#define RELAY_GARDEN -- signal garden
 * 	#define RELAY_ACME -- Acme traffic signal
 * 	#define RELAY_GIANT -- Rail giants
 */
#define SIGNAL_GARDEN	/* Use signal garden relays */

#ifdef RELAY_GARDEN
extern class Saint Saint1;	// First saint relay
extern class Saint Saint2;	// Second saint relay
#endif // RELAY_GARDEN

/**
 *  On/off state
 *
 *  @note this is made a enum class so we don't have to worry
 *  about mapping things like true/false to on/off state.
 *  The class makes things obvous.
 */
enum class RELAY_STATE {RELAY_OFF, RELAY_ON};
enum class RELAY_NAME;

#include "orig-relay.h"
#ifndef RELAY_ACME
#include "saint-relay.h"
extern Saint Saint1;
extern Saint Saint2;
#endif // RELAY_ACME

/**
 * Except thrown when an error occurs
 *
 * All it does is contain a string which explains the error
 */
class RelayError: public std::exception {
    public:
	const std::string error;	// Error message
    public:
	RelayError(const char* const _error):error(_error) {};
	RelayError(const RelayError&) = default;
	RelayError(RelayError&&) = default;
	~RelayError() = default;
	RelayError& operator = (const RelayError&) = default;
	RelayError& operator = (RelayError&&) = default;

	const char* what(void) {
	    return (error.c_str());
	}
};

#define ORIG(x) [](auto ThreadName, auto state)->void {OrigRelay::Relay(ThreadName,  x, state);}
#define SAINT1(x) [](auto ThreadName, auto state)->void {Saint1.SetRelay(ThreadName, x, state);}
#define SAINT2(x) [](auto ThreadName, auto state)->void {Saint2.SetRelay(ThreadName, x, state);}
#ifdef RELAY_GARDEN
/* Cute trick to generate relay data in a variety of different ways */
#define RELAY_LIST 	                                                           \
    D(R3_RED,     "a) 3 Round Red",            'a', ORIG(0)), /* [0] Original */   \
    D(R3_YELLOW,  "b) 3 Round Yellow",         'b', ORIG(1)), /* [1] Original */   \
    D(R3_GREEN,   "c) 3 Round Green",          'c', ORIG(2)), /* [2] Original */   \
    D(TS_LEFT,    "d) Track Semaphore Left",   'd', ORIG(3)), /* [3] Original */   \
    D(TS_RIGHT,   "e) Track Semaphore Right",  'e', ORIG(4)), /* [4] Original */   \
    D(DOTS,       "f) Dots",                   'f', ORIG(5)), /* [5] Original */   \
    D(G_LIGHTS,   "g) Griswold Lights",        'g', ORIG(6)), /* [6] Original */   \
    D(WHITE,      "h) White",                  'h', ORIG(7)), /* [7] Original */   \
    D(VLB_GREEN,  "i) VLB Green",              'i', ORIG(8)), /* [8] Original */   \
    D(VLB_YELLOW, "j) VLB Yellow",             'j', ORIG(9)), /* [9] Original */   \
    D(OPEN_K,     "k) Open",                   'k', ORIG(10)), /* [10] Original */ \
    D(VLB_RED,    "l) VLB Red",                'l', ORIG(11)), /* [11] Original */ \
    D(T_GREEN,    "m) Tall Green",             'm', ORIG(12)), /* [14] Original */ \
    D(T_YELLOW,   "n) Tall Yellow",            'n', ORIG(13)), /* [13] Original */ \
    D(T_RED,      "o) Tall Red",               'o', ORIG(14)), /* [14] Original */ \
    D(H2,         "p) H2",                     'p', ORIG(15)), /* [15] Original */ \
                                                                                   \
    D(W3_COMMON, "1) 3W Common", '1', SAINT2(1)), /* [5] 3W Common */              \
    D(SAINT_1_2, "2) Saint 1.2", '2', SAINT2(2)), /* [2] TODO: Saint */            \
    D(SAINT_1_3, "3) Saint 1.3", '3', SAINT2(3)), /* [3] TODO: Saint */            \
    D(SAINT_1_4, "4) Saint 1.4", '4', SAINT2(4)), /* [4] TODO: Saint */            \
    D(SAINT_1_5, "5) Dead",      '5', SAINT2(5)), /* [5] Dead */                   \
    D(W3_RED,    "6) 3W Red",    '6', SAINT2(6)), /* [6] 3W Red */                 \
    D(W3_YELLOW, "7) 3W Yellow", '7', SAINT2(7)), /* [7] 3W Yellow */              \
    D(W3_GREEN,  "8) 3W Green",  '8', SAINT2(8)), /* [8] 3W Green */               \
                                                                                   \
    D(LWW,        "A) LWW",       'A', SAINT1(1)), /* [1] Saint2 */                \
    D(BELL,       "B) BELL",      'B', SAINT1(2)), /* [2] Saint2 */                \
    D(GRISWALD,   "C) Griswald",  'C', SAINT1(3)), /* [3] Saint2 */                \
    D(UWW,        "D) UWW",       'D', SAINT1(4)), /* [4] Saint2 */                \
    D(SAINT_2_5,  "E)Sait 2.5",   'E', SAINT1(5)), /* [5] TODO: Saint */           \
    D(XING_ARM,   "F)Xing Arm",   'F', SAINT1(6)), /* [6] Saint2 */                \
    D(XING_LIGHT, "G)Xing Light", 'G', SAINT1(7)), /* [7] Saint2 */                \
    D(XING_BELL,  "H)Xing Bell",  'H', SAINT1(8)), /* [8] Saint2 */                \
    
#endif // RELAY_GARDEN

#ifdef RELAY_ACME
#define RELAY_LIST 	                                                                      \
    D(H1_MOTOR_POWER, "a) H1: Motor Power", 'a', ORIG(0)),      /* [0] H1: Arm Motor Power */ \
    D(H1_MOTOR_DIR,   "b) H1: Motor Dir.",  'b', ORIG(1)),      /* [1] H1: Motor Power     */ \
    D(H1_FOLD,        "c) H1: Fold",        'c', ORIG(2)),	/* [2] H1: Fold            */ \
										              \
    D(H1_GREEN,       "d) H1: Green",       'd', ORIG(3)),	/* [3] H1: Green           */ \
    D(DEAD_4,         "e) *Dead*",          'e', ORIG(4)),	/* [4] Was --H1: Bell -- Now dead */ \
                                                                                              \
    D(H1_YELLOW,      "f) H1: Yellow",      'f', ORIG(5)),	/* [5] H1: Yellow          */ \
    D(H1_RED,         "g) H1: Red",         'g', ORIG(6)),	/* [6] H1: Red             */ \
                                                                                              \
    D(H1_BELL,        "h) H1: Bell",        'h', ORIG(7)),	/* [7] H1 BELL             */ \
    D(H2_BELL,        "i: H2: Bell",        'i', ORIG(8)),	/* [8] H2: Bell            */ \
                                                                                              \
    D(H2_RED,         "j: H2: Red",         'j', ORIG(9)),	/* [9] H2: Red             */ \
    D(H2_YELLOW,      "k: H2: Yellow",      'k', ORIG(10)),	/* [10] H2: Yellow         */ \
    D(DEAD_11,        "l: DEAD 11",         'l', ORIG(11)),	/* [11] Was bell, now dead */ \
    D(H2_GREEN,       "m: H2: Green",       'm', ORIG(12)),	/* [12] H2: Green          */ \
										              \
    D(H2_FOLD,        "n: H2: Fold",        'n', ORIG(13)),	/* [13] H2: Fold           */ \
    D(H2_MOTOR_DIR,   "o: H2: Motor Dir.",  'o', ORIG(14)),     /* [14] H2: Motor Power    */ \
    D(H2_MOTOR_POWER, "p: H2: Motor Power", 'p', ORIG(15)),     /* [15] H2: Arm Motor Power */

#define LAST_RELAY H2_MOTOR_POWER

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

// Relay assignments
enum class RELAY_NAME {
#define D(A, B, C, D) A
    RELAY_LIST
#undef D
};

// Function to call to turn a realy on or off
typedef void RelayFunct(const char* const ThreadName, const RELAY_STATE OnOff);
/**
 * Information and how to use a single relay
 */
struct RelayInfoStruct {
    const char* const name;	// Name of the relay
    const char id;		// Character id of the device
    RelayFunct* FunctPtr;	// Relay on/off command
};
// Information about the various relays
extern struct RelayInfoStruct RelayInfo[];
#endif // __RELAY_H__
