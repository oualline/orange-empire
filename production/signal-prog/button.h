/**
 * @brief Button codes sent from the input programs to garden
 */
#ifndef __BUTTON_H__
#define __BUTTON_H__
/**
 * @brief The buttons
 *
 * Each value is the character written to the input pipe.
 * Update button_test if changed.
 */
enum class BUTTONS {
    // North side
    H2 = '0',		///< [0] H2, north size, entrace
    W4,			///< [1] 4 White light signal
    ARM,		///< [2] Crossing arm

    // South Side
    SOUTH,		///< [3] two 3 color lights south side

    // East Side
    LWW,		///< [4] Lower wig wage
    BELL,		///< [5] Crossing bell
    UWW,		///< [6] Upper wig wage

    // West Side
    GRISWALD,		///< [7] Griswold rotating banner
    BIG_ROUND,		///< [8] Big round signal
    TRACK_SEMAPHORE	///< [9] Track Semaphores, dots, white light
};
static const BUTTONS FIRST_BUTTON = BUTTONS::H2;	///< Last button in the list
static const BUTTONS LAST_BUTTON = BUTTONS::TRACK_SEMAPHORE;	///< Last button in the list
#endif // __BUTTON_H__
