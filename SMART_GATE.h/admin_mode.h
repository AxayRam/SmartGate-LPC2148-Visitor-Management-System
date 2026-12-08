/**
 * @file    admin_mode.h
 * @brief   Declarations for Administrator Mode, RTC update routines, and LCD
 * clock.
 */

#ifndef ADMIN_MODE_H /* Include guard: prevent multiple inclusion    */
#define ADMIN_MODE_H /* Define ADMIN_MODE_H guard macro              */

/*----------------------------------------------------------------------------
 * Admin Mode & RTC Update Prototypes
 *----------------------------------------------------------------------------*/
void update_RTC(void);   /* Prototype: update Day, Time, and Date in RTC */
void update_day(void);   /* Prototype: update RTC DOW (0=SUN..6=SATUR)   */
void update_time(void);  /* Prototype: update Hour, Minute, and Second   */
void update_hour(void);  /* Prototype: update RTC HOUR (0 - 12)          */
void update_minut(void); /* Prototype: update RTC MIN (0 - 59)           */
void update_sec(void);   /* Prototype: update RTC SEC (0 - 59)           */
void update_date(void);  /* Prototype: update RTC DOM (leap-year aware)  */
void update_month(void); /* Prototype: update RTC MONTH (1 - 12)         */
void update_year(void);  /* Prototype: update RTC YEAR (2000 - 2099)     */
void update_dates(void); /* Prototype: update Year, Month, and Date      */
void print(void);        /* Prototype: display live RTC on 16x2 LCD      */
void menu(void);         /* Prototype: password-protected Admin Menu     */

#endif /* ADMIN_MODE_H */ /* End of ADMIN_MODE_H include guard            */
