/**
 * @file    entry_mode.h
 * @brief   Declaration for Visitor Entry Mode handler.
 */

#ifndef ENTRY_MODE_H
#define ENTRY_MODE_H

/*----------------------------------------------------------------------------
 * Entry Mode Function Prototype
 *----------------------------------------------------------------------------*/

/**
 * @brief Handles SW1 visitor entry: checks capacity, reads 6-char ID,
 *        validates against Flash list, rejects duplicates, logs entry.
 */
void entry_mode(void);

#endif /* ENTRY_MODE_H */
