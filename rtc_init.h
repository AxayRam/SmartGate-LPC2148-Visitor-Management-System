/**
 *    rtc_init.h
 *    Declaration for LPC2148 / LPC2129 on-chip Real-Time Clock setup.
 */

#ifndef RTC_INIT_H
#define RTC_INIT_H

/*----------------------------------------------------------------------------
 * Real-Time Clock Initialization Prototype
 *----------------------------------------------------------------------------*/

/**
 * Initializes and enables the internal RTC clock source.
 */
void init_rtc(void);

#endif /* RTC_INIT_H */
