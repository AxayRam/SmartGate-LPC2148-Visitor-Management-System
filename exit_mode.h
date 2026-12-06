/**
 *     exit_mode.h
 *   Declaration for Visitor Exit Mode handler.
 */

#ifndef EXIT_MODE_H
#define EXIT_MODE_H

/*----------------------------------------------------------------------------
 * Exit Mode Function Prototype
 *----------------------------------------------------------------------------*/

/**
 *  Handles SW2 visitor exit: verifies occupancy, reads 6-char ID,
 *        computes stay duration (with midnight rollover), removes record.
 */
void exit_mode(void);

#endif /* EXIT_MODE_H */
