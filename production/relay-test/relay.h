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


/**
 *  On/off state
 *
 *  @note this is made a enum class so we don't have to worry
 *  about mapping things like true/false to on/off state.
 *  The class makes things obvous.
 */
enum class RELAY_STATE {RELAY_OFF, RELAY_ON};
enum class RELAY_NAME;

#ifdef RELAY_ACME
#include "gpio-relay.h"
#endif // RELAY_ACME

#ifdef RELAY_GARDEN
#include "saint-relay.h"
#include "orig-relay.h"
extern class Saint Saint1;	// First saint relay
extern class Saint Saint2;	// Second saint relay
#endif // RELAY_GARDEN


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

#define GPIO(x)   [](auto ThreadName, auto state)->void {GpioRelay::Relay(ThreadName,x, state);}
#define ORIG(x)   [](auto ThreadName, auto state)->void {OrigRelay::Relay(ThreadName,x, state);}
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
    D(LWW,        "A) LWW",       'A', SAINT1(1)), /* [1] Lower wig wag */         \
    D(BELL,       "B) BELL",      'B', SAINT1(2)), /* [2] Xing bel */              \
    D(GRISWALD,   "C) Griswald",  'C', SAINT1(3)), /* [3] Griswald */              \
    D(UWW,        "D) UWW",       'D', SAINT1(4)), /* [4] Upper wig wag */         \
    D(SAINT_2_5,  "E)Sait 2.5",   'E', SAINT1(5)), /* [5] TODO: Saint */           \
    D(XING_ARM,   "F)Xing Arm",   'F', SAINT1(6)), /* [6] xing arm */              \
    D(XING_LIGHT, "G)Xing Light", 'G', SAINT1(7)), /* [7] xing light */            \
    D(XING_BELL,  "H)Xing Bell",  'H', SAINT1(8)), /* [8] xing bell */             \

#endif // RELAY_GARDEN

/*
 * ACME Relay mapping
 *
 * SSR Solid state relay number (Dir=directional relay)
 * GPIO Gpio pin as marked on hat
 * BCM Broadcom ping as required by Wiring PI
 * Header Acme header number / Mot=motor relay
 * Usage  What it's used for
 *
 * SSR	GPIO	BCM	Header	Usage
 * S11	io26	25	Mot 	H1/m
 * S12	io12	26	Fold	H1/4
 * S13	io22	23	Green	H1/6	
 * S14	io21	29	Bell	H1/7
 * S15	io27	2	Yellow	H1/8
 * S16	io13	3	Red	H1/9	
 * Dir	io17	0 	Dir	H1/d
 *
 * S21	io16	27	Red	H2/9 	-- 25/6
 * S22	io6	22	Yellow	H2/8
 * S23	io5	21	Bell	H2/7 
 * S24	io25	6	Green	H2/6 	-- 16/27
 * S25	io24	5	Fold	H2/4
 * S26	io19	24	Motor
 * Dir	io23	4	Direction
 *
 * Lights on board
 *  V  0  x  x  x  14 b  b (14=blue)
 *  V  B  B  5  6  21 22 x
 *  R  4  3  x  x  26 27 24
 *  R  B  B  x  2  29 23 25
 */
#ifdef RELAY_ACME
#define RELAY_LIST 	                                                                  \
    D(H1_MOTOR_POWER, "m) H1: Motor Power", 'm', GPIO(25)),    /*[0] H1/m Motor Power     */ \
    D(H1_MOTOR_DIR,   "d) H1: Motor Dir.",  'd', GPIO(0)),     /*[1] H1/d Motor Direction */ \
    D(H1_FOLD,        "f) H1: Fold",        'f', GPIO(26)),    /*[2] H1/4: Fold           */ \
    D(H1_GREEN,       "g) H1: Green",       'g', GPIO(23)),    /*[3] H1/6: Green          */ \
    D(H1_YELLOW,      "y) H1: Yellow",      'y', GPIO(2)),     /*[4] H1/8: Yellow         */ \
    D(H1_RED,         "r) H1: Red",         'r', GPIO(3)),     /*[5] H1/9: Red            */ \
    D(H1_BELL,        "b) H1: Bell",        'b', GPIO(29)),    /*[6] H1/7: Bell           */ \
								     	                  \
                                                                                          \
    D(H2_MOTOR_POWER, "M) H2: Motor Power", 'M', GPIO(24)),     /* H2/d: Motor Power   */ \
    D(H2_MOTOR_DIR,   "D) H2: Motor Dir.",  'D', GPIO(4)),      /* H2/m: Motor Dir     */ \
    D(H2_FOLD,        "F) H2: Fold",        'F', GPIO(5)),	/* H2/4: Fold          */ \
    D(H2_GREEN,       "G) H2: Green",       'G', GPIO(6)),	/* H2/6: Green         */ \
    D(H2_YELLOW,      "Y) H2: Yellow",      'Y', GPIO(22)),	/* H2/9: Yellow        */ \
    D(H2_RED,         "R) H2: Red",         'R', GPIO(27)),	/* H2/8: Red           */ \
    D(H2_BELL,        "B) H2: Bell",        'B', GPIO(21)),	/* H2/7: Bell          */ 

#define LAST_RELAY H2_BELL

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
