/**
 *     admin_mode.h
 *    Declarations for Administrator Mode, RTC update routines, and LCD clock.
 */

#ifndef ADMIN_MODE_H
#define ADMIN_MODE_H

/*----------------------------------------------------------------------------
 * Administrator Mode & Real-Time Clock (RTC) Update Prototypes
 *----------------------------------------------------------------------------*/
void update_RTC(void);   /* Sequentially update Day, Time, and Date   */
void update_day(void);   /* Update Day of Week (DOW: 0 = SUN .. 6 = SATUR)   */
void update_time(void);  /* Sequentially update Hour, Minute, and Second  */
void update_hour(void);  /* Update RTC HOUR register (validated 0 - 12)  */
void update_minut(void); /* Update RTC MIN register (validated 0 - 59) */
void update_sec(void);   /* Update RTC SEC register (validated 0 - 59)   */
void update_date(
    void); /* Update RTC DOM register (1 - 28/29/30/31, leap-aware)  */
void update_month(void); /* Update RTC MONTH register (validated 1 - 12) */
void update_year(void);  /* Update RTC YEAR register (validated 2000 - 2099)  */
void update_dates(void); /* Sequentially update Year, Month, and Date */
void print(void); /* Display live RTC time, weekday, and date on 16x2 LCD   */
void menu(void);  /* Password-authenticated Admin Mode menu handler         */

#endif /* ADMIN_MODE_H */
