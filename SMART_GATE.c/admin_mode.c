/**
 * @file    admin_mode.c
 * @brief   Password-protected Administrator Mode, RTC editing, and LCD clock.
 */

#include"smart_gate.h"                    /* Include master SmartGate header & LPC21xx SFRs */

int i;                                    /* Global keypad digit loop counter               */
char k;                                   /* Global variable storing last pressed key       */
int pass=1234;                            /* Predefined 4-digit Administrator password      */
unsigned char day[][7]={ "SUN","MON" ,"TUES","WEDNES","THRUS","FRI","SATUR" }; /* Weekday strings */

/**
 * @brief Sequentially updates Weekday, Time, and Date in the internal RTC.
 */
void update_RTC(void){                    /* Begin full RTC update function                 */

	  lcd_cmd(0x01);                        /* Clear 16x2 LCD display                         */
	  lcd_cmd(0x80);                        /* Move LCD cursor to Line 1, Column 0            */
  	  lcd_str("update_rtc");                /* Display "update_rtc" banner on LCD             */
	  delay_s(2);                           /* Wait ~2 seconds before prompting for day       */
	  update_day();                         /* Call function to update Day of Week (DOW)      */
	  update_time();                        /* Call function to update Hour, Min, and Sec     */
	  update_dates();                       /* Call function to update Year, Month, and Date  */
}                                         /* End of update_RTC()                            */

/**
 * @brief Sequentially updates Year, Month, and Day of Month in the RTC.
 */
void update_dates(void){                  /* Begin full date update helper function         */
	update_year();                          /* Call function to input and validate Year       */
	update_month();                         /* Call function to input and validate Month      */
	update_date();                          /* Call function to input and validate Date       */

}                                         /* End of update_dates()                          */

/**
 * @brief Prompts for and validates a 4-digit Year (2000 - 2099) into RTC YEAR.
 */
void update_year(void)                    /* Begin RTC Year update function                 */
{                                         /* Open update_year() function body               */
    j: lcd_cmd(0x01);                     /* Label 'j' for retry; clear LCD display         */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("enter_year");             /* Prompt user to enter 4-digit year              */
       i=5;                               /* Set loop count for 4 digits + '#' confirm      */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       YEAR=0;                            /* Reset RTC YEAR register before input           */
       while(i)                           /* Loop until 4 digits entered or '#' pressed     */
       {                                  /* Open while loop body                           */
           k=find_key();                  /* Wait for next debounced key from 4x4 keypad    */
		   if(k=='*'){                        /* Check if backspace ('*') key was pressed       */
		    YEAR=YEAR/10;;                    /* Drop last decimal digit from YEAR register     */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh entered digits     */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
            lcd_str("enter_year");        /* Re-display "enter_year" prompt on Line 1       */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(YEAR);                  /* Display remaining digits of YEAR on Line 2     */
			continue;		                        /* Skip remaining checks and scan next key        */
		  }                                   /* End '*' backspace block                        */
           if(k=='#')                     /* Check if confirm ('#') key was pressed         */
           {                              /* Open confirm branch                            */
               break;                     /* Exit keypad input loop early                   */
           }                              /* Close confirm branch                           */
           else                           /* Otherwise handle digit or non-digit keys       */
           {                              /* Open else branch                               */
               if(k>='0' && k<='9')       /* Accept numeric keys '0' through '9' only       */
               {                          /* Open numeric digit branch                      */
                   lcd_data(k);           /* Echo pressed digit onto LCD Line 2             */
                   YEAR=(YEAR*10)+(k-'0');/* Shift previous digits left and add new digit   */
                   i--;                   /* Decrement remaining digit slot counter         */
               }                          /* Close numeric digit branch                     */
               else                       /* Else key is not '0'-'9' (e.g. 'A'-'D')         */
               {                          /* Open non-numeric ignore branch                 */
                   continue;              /* Ignore key and wait for next valid digit       */
               }                          /* Close non-numeric ignore branch                */
           }                              /* Close else branch                              */
       }                                  /* End year keypad input while loop               */

       if(YEAR<2000 || YEAR>2099)         /* Validate YEAR is within 2000 to 2099           */
       {                                  /* Open invalid year branch                       */
	       YEAR=0;                          /* Reset invalid YEAR register back to 0          */
           lcd_cmd(0x01);                 /* Clear LCD display                              */
				 lcd_cmd(0x80);                   /* Move LCD cursor to Line 1, Column 0            */
           lcd_str("enter_valid_year");   /* Show invalid year error message                */
           delay_s(1);                    /* Hold error message for ~1 second               */
           goto j;                        /* Jump back to label 'j' to re-enter year        */
       }                                  /* Close invalid year branch                      */

       lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("YEAR_updated");           /* Display year update confirmation               */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       lcd_int_num(YEAR);                 /* Display newly updated 4-digit YEAR             */
       delay_s(2);                        /* Hold confirmation for ~2 seconds               */
}                                         /* End of update_year()                           */

/**
 * @brief Prompts for and validates Month (1 - 12) into RTC MONTH register.
 */
void update_month(void)                   /* Begin RTC Month update function                */
{                                         /* Open update_month() function body              */
    j: lcd_cmd(0x01);                     /* Label 'j' for retry; clear LCD display         */
	lcd_cmd(0x80);                          /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("enter_month_1-12");       /* Prompt user to enter month from 1 to 12        */
       i=3;                               /* Set loop count for 2 digits + '#' confirm      */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       MONTH=0;                           /* Reset RTC MONTH register before input          */
       while(i)                           /* Loop until 2 digits entered or '#' pressed     */
       {                                  /* Open while loop body                           */
           k=find_key();                  /* Wait for next debounced key from keypad        */
		    if(k=='*'){                       /* Check if backspace ('*') key was pressed       */
		    MONTH=MONTH/10;;                  /* Drop last decimal digit from MONTH register    */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh prompt & digits    */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
              lcd_str("enter_month_1-12");/* Re-display month prompt on Line 1              */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(MONTH);                 /* Display remaining digit of MONTH               */
			continue;		                        /* Continue waiting for next key                  */
		  }                                   /* End '*' backspace block                        */

           if(k=='#')                     /* Check if confirm ('#') key was pressed         */
           {                              /* Open confirm branch                            */
               break;                     /* Exit month input loop early                    */
           }                              /* Close confirm branch                           */
           else                           /* Otherwise handle digit or non-digit key        */
           {                              /* Open else branch                               */
               if(k>='0' && k<='9')       /* Accept numeric keys '0' through '9' only       */
               {                          /* Open numeric digit branch                      */
                   lcd_data(k);           /* Echo entered digit onto LCD Line 2             */
                   MONTH=(MONTH*10)+(k-'0'); /* Shift digits left and add new digit         */
                   i--;                   /* Decrement remaining digit slot counter         */
               }                          /* Close numeric digit branch                     */
               else                       /* Else key is non-numeric                        */
               {                          /* Open non-numeric ignore branch                 */
                   continue;              /* Ignore key and scan next key                   */
               }                          /* Close non-numeric ignore branch                */
           }                              /* Close else branch                              */
       }                                  /* End month keypad input while loop              */

       if(MONTH<1 || MONTH>12)            /* Validate MONTH is between 1 and 12             */
       {                                  /* Open invalid month branch                      */
	    MONTH=0;                            /* Reset invalid MONTH register to 0              */
           lcd_cmd(0x01);                 /* Clear LCD display                              */
				   lcd_cmd(0x80);                 /* Move LCD cursor to Line 1, Column 0            */
           lcd_str("enter_valid_month");  /* Show invalid month error message               */
           delay_s(2);                    /* Hold error message for ~2 seconds              */
           goto j;                        /* Jump back to label 'j' to re-enter month       */
       }                                  /* Close invalid month branch                     */

       lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("MONTH_updated");          /* Display month update confirmation              */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       lcd_data((MONTH/10)+48);           /* Display month tens digit in ASCII              */
       lcd_data((MONTH%10)+48);           /* Display month units digit in ASCII             */
       delay_s(2);                        /* Hold confirmation for ~2 seconds               */
}                                         /* End of update_month()                          */

/**
 * @brief Prompts for and validates Day of Month (DOM) using month/leap-year max_date.
 */
void update_date(void)                    /* Begin RTC Date (DOM) update function           */
{                                         /* Open update_date() function body               */

     int max_date=0,date=0;               /* Max days for current month & entered date copy */
 j:                                       /* Label 'j' for retry on invalid date            */
    if(MONTH==1 || MONTH==3 || MONTH==5 || MONTH==7 || /* Check 31-day months part 1      */
       MONTH==8 || MONTH==10 || MONTH==12)             /* Check 31-day months part 2      */
    {                                     /* Open 31-day month branch                       */
        max_date=31;                      /* Set maximum days in month to 31                */
    }                                     /* Close 31-day month branch                      */
    else if(MONTH==4 || MONTH==6 || MONTH==9 || MONTH==11) /* Check 30-day months         */
    {                                     /* Open 30-day month branch                       */
        max_date=30;                      /* Set maximum days in month to 30                */
    }                                     /* Close 30-day month branch                      */
    else                                  /* Else MONTH == 2 (February)                     */
    {                                     /* Open February branch                           */
        if((YEAR%400==0) || (YEAR%4==0 && YEAR%100!=0)) /* Check Gregorian leap-year rule */
            max_date=29;                  /* Leap-year February has 29 days                 */
        else                              /* Common-year February                           */
            max_date=28;                  /* Non-leap-year February has 28 days             */
    }                                     /* Close February branch                          */

     lcd_cmd(0x01);                       /* Clear LCD display                              */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("enter_date_1-");          /* Display date entry prompt prefix               */
       lcd_data((max_date/10)+48);        /* Display max_date tens digit in ASCII           */
       lcd_data((max_date%10)+48);        /* Display max_date units digit in ASCII          */

       i=3;                               /* Set loop count for 2 digits + '#' confirm      */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       DOM=0;	                            /* Reset RTC DOM register before input            */
       while(i)                           /* Loop until 2 digits entered or '#' pressed     */
       {                                  /* Open while loop body                           */
           k=find_key();                  /* Wait for next debounced key from keypad        */
		    if(k=='*'){                       /* Check if backspace ('*') key was pressed       */
			DOM=DOM/10;;                        /* Drop last decimal digit from DOM register      */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh prompt & digits    */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
            lcd_str("enter_date_1-");     /* Re-display date prompt prefix                  */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(DOM);                   /* Display remaining digit of DOM                 */
			continue;		                        /* Continue waiting for next key                  */
		  }	                                  /* End '*' backspace block                        */

           if(k=='#')  {                  /* Check if confirm ('#') key was pressed         */
               break;                     /* Exit date input loop early                     */
			   }                                /* Close confirm branch                           */

           else if(k>='0' && k<='9')      /* Else accept numeric digits '0' through '9'     */
           {                              /* Open numeric digit branch                      */
               lcd_data(k);               /* Echo entered digit onto LCD Line 2             */
               DOM=(DOM*10)+(k-'0');      /* Append digit to RTC DOM register               */
			   date=(date*10)+(k-'0');          /* Append digit to local date validation variable */
               i--;                       /* Decrement remaining digit slot counter         */
           }                              /* Close numeric digit branch                     */
       }                                  /* End date keypad input while loop               */

       if(date<1 || date>31)              /* Check if entered date is outside 1..31         */
       {                                  /* Open invalid date branch                       */
	         DOM=0;                         /* Reset invalid RTC DOM register                 */
			date=0;                             /* Reset local date accumulator                   */
            lcd_cmd(0x01);                /* Clear LCD display                              */
    	    lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
           lcd_str("enter_valid_date");   /* Show invalid date error message                */
           delay_s(2);                    /* Hold error message for ~2 seconds              */
           goto j;                        /* Jump back to label 'j' to re-enter date        */
       }                                  /* Close invalid date branch                      */

       lcd_cmd(0x01);                     /* Clear LCD display                              */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
       lcd_str("DATE_updated");           /* Display date update confirmation               */
       lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
       lcd_data((DOM/10)+48);             /* Display DOM tens digit in ASCII                */
       lcd_data((DOM%10)+48);             /* Display DOM units digit in ASCII               */
       delay_s(2);                        /* Hold confirmation for ~2 seconds               */
}                                         /* End of update_date()                           */

/**
 * @brief Prompts for Day of Week (0 = SUN .. 6 = SATUR) and updates RTC DOW.
 */
void update_day(void){                    /* Begin RTC Day-of-Week update function          */
	lcd_cmd(0x01);                          /* Clear LCD display                              */
	  lcd_cmd(0x80);                        /* Move LCD cursor to Line 1, Column 0            */
	  lcd_str("enter_day_0-6");             /* Prompt user for weekday digit 0-6              */
	  i=2;                                  /* Set loop count for 1 digit + '#' confirm       */
	  lcd_cmd(0xc0);                        /* Move LCD cursor to Line 2, Column 0            */
	     while(i){                          /* Loop until valid weekday or '#' pressed        */
		         k=find_key();                /* Wait for debounced key from keypad             */
	             if(k=='#'){                /* Check if confirm ('#') key was pressed         */
			              break;                /* Exit weekday input loop                        */
						  }                           /* Close confirm branch                           */

		           else{                      /* Otherwise check if valid weekday key           */
		                if(k>='0'  && k<='6' ){ /* Accept only digits '0' through '6'           */
		                               lcd_data(k); /* Echo entered digit on LCD Line 2         */
			                             DOW= k-48;   /* Convert ASCII ('0'-'6') to DOW (0-6)     */
 i--;                                     /* Decrement remaining input slot counter         */
		                  }                   /* Close valid weekday digit branch               */
		                else{                 /* Else key is outside '0'..'6'                   */
						       i++;                 /* Increment loop counter before continue         */
		                      continue;       /* Re-prompt / wait for valid weekday digit       */
		                     }                /* Close invalid weekday key branch               */
	               	 }                      /* Close else branch                              */

	              }                         /* End weekday keypad input while loop            */
			 lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
	         lcd_str("day_updated");        /* Display weekday update confirmation            */
			 lcd_cmd(0xc0);                     /* Move LCD cursor to Line 2, Column 0            */
			 lcd_str(day[DOW]);                 /* Display updated weekday string on Line 2       */
			 delay_s(2);                        /* Hold confirmation for ~2 seconds               */

}                                         /* End of update_day()                            */

/**
 * @brief Sequentially updates Hour, Minute, and Second in the internal RTC.
 */
void update_time(void){                   /* Begin full time update helper function         */
       update_hour();                     /* Call function to update RTC HOUR               */
	     update_minut();                    /* Call function to update RTC MIN                */
	     update_sec();                      /* Call function to update RTC SEC                */
}                                         /* End of update_time()                           */

/**
 * @brief Prompts for and validates Hour (0 - 23) into RTC HOUR register.
 */
void update_hour(void){                   /* Begin RTC Hour update function                 */
 j: lcd_cmd(0x01);                        /* Label 'j' for retry; clear LCD display         */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
	  lcd_str("enter_hour_0-23");           /* Prompt user to enter hour (0-23)               */
	  i=3;                                  /* Set loop count for 2 digits + '#' confirm      */
	  lcd_cmd(0xc0);                        /* Move LCD cursor to Line 2, Column 0            */
	HOUR=0;                                 /* Reset RTC HOUR register before input           */
	     while(i){                          /* Loop until 2 digits entered or '#' pressed     */
		         k=find_key();                /* Wait for debounced key from keypad             */
				  if(k=='*'){                     /* Check if backspace ('*') key was pressed       */
		    HOUR=HOUR/10;;                    /* Drop last decimal digit from HOUR register     */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh prompt & digits    */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
            lcd_str("enter_hour_0-23");   /* Re-display hour prompt on Line 1               */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(HOUR);                  /* Display remaining digit of HOUR                */
			continue;		                        /* Skip rest of loop and read next key            */
		  }                                   /* End '*' backspace block                        */
	             if(k=='#' ){               /* Check if confirm ('#') key was pressed         */
			              break;                /* Exit hour input loop early                     */
		           }                          /* Close confirm branch                           */
		           else{                      /* Otherwise handle digit or non-digit key        */
		                if(k>='0'  && k<='9' ){ /* Accept numeric digits '0' through '9'        */
		                             lcd_data(k); /* Echo entered digit onto LCD Line 2       */
                      HOUR  = (HOUR*10) + (k - '0'); /* Append digit to RTC HOUR reg    */
		                  }                   /* Close numeric digit branch                     */
		                else{                 /* Else key is non-numeric                        */
		                      continue;       /* Ignore key and read next key                   */
		                     }                /* Close non-numeric ignore branch                */
	               	 }                      /* Close else branch                              */
	                	 i--;                 /* Decrement remaining input slot counter         */
	              }                         /* End hour keypad input while loop               */
			 if(HOUR>24){                       /* Check if entered HOUR exceeds 24               */
			 HOUR=0;                            /* Reset invalid HOUR register to 0               */
			 		lcd_cmd(0x01);                  /* Clear LCD display                              */
				 lcd_cmd(0x80);                   /* Move LCD cursor to Line 1, Column 0            */
	        lcd_str("enter_valid_HOUR");    /* Show invalid hour error message                */
				 delay_s(2);                      /* Hold error message for ~2 seconds              */
			  goto j;                           /* Jump back to label 'j' to re-enter hour        */
			 }                                  /* End hour validation check                      */

			 lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
	    lcd_str("HOUR updated");            /* Display hour update confirmation               */
			lcd_cmd(0xc0);                      /* Move LCD cursor to Line 2, Column 0            */
			lcd_data((HOUR/10)+48);             /* Display hour tens digit in ASCII               */
		  lcd_data((HOUR%10)+48);             /* Display hour units digit in ASCII              */

			delay_s(2);                         /* Hold confirmation for ~2 seconds               */

}                                         /* End of update_hour()                           */

/**
 * @brief Prompts for and validates Minute (0 - 59) into RTC MIN register.
 */
void update_minut(void){                  /* Begin RTC Minute update function               */
int min=0;                                /* Local accumulator copy for minute validation   */

	j:                                      /* Label 'j' for retry on invalid minute          */

	 lcd_cmd(0x01);                         /* Clear LCD display                              */
	  lcd_cmd(0x80);                        /* Move LCD cursor to Line 1, Column 0            */
	  lcd_str("enter_min_0-59");            /* Prompt user to enter minute (0-59)             */
	  i=3;                                  /* Set loop count for 2 digits + '#' confirm      */
	  lcd_cmd(0xc0);                        /* Move LCD cursor to Line 2, Column 0            */
	    MIN=0;                              /* Reset RTC MIN register before input            */
	     while(i){                          /* Loop until 2 digits entered or '#' pressed     */
		         k=find_key();                /* Wait for debounced key from keypad             */
				 		  if(k=='*'){                 /* Check if backspace ('*') key was pressed       */
		    MIN=MIN/10;                       /* Drop last decimal digit from MIN register      */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh prompt & digits    */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
            lcd_str("enter_min_0-59");    /* Re-display minute prompt on Line 1             */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(MIN);                   /* Display remaining digit of MIN                 */
			continue;		                        /* Skip rest of loop and read next key            */
		  }                                   /* End '*' backspace block                        */
	             if(k=='#' ){               /* Check if confirm ('#') key was pressed         */
			              break;                /* Exit minute input loop early                   */
		           }                          /* Close confirm branch                           */
		           else  {                    /* Otherwise handle digit or non-digit key        */
		              if(k>='0'  && k<='9' ){   /* Accept numeric digits '0' through '9'        */
		              lcd_data(k);            /* Echo entered digit onto LCD Line 2             */
                      MIN  = (MIN*10) + (k -'0'); /* Append digit to RTC MIN register       */
					  min  = (min*10) + (k -'0');     /* Append digit to local min variable     */
                  	 i--;                 /* Decrement remaining digit slot counter         */
		                  }                   /* Close numeric digit branch                     */
		                else{                 /* Else key is non-numeric                        */
		                      continue;       /* Ignore key and read next key                   */
		                     }                /* Close non-numeric ignore branch                */
	               }                        /* Close else branch                              */
	              }                         /* End minute keypad input while loop             */

			 if( min>60) {                      /* Check if entered minute exceeds 60             */
			     MIN=0;                         /* Reset invalid RTC MIN register                 */
				 min=0;                           /* Reset local min validation variable            */
		         lcd_cmd(0x01);               /* Clear LCD display                              */
				 lcd_cmd(0x80);                   /* Move LCD cursor to Line 1, Column 0            */
	             lcd_str("enter_valid_MIN");/* Show invalid minute error message              */
				 delay_s(2);                      /* Hold error message for ~2 seconds              */
			     goto j;                        /* Jump back to label 'j' to re-enter minute      */
			 }                                  /* End minute validation check                    */

			 lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
	    lcd_str("MIN_updated");             /* Display minute update confirmation             */
			lcd_cmd(0xc0);                      /* Move LCD cursor to Line 2, Column 0            */
			lcd_data((MIN/10)+48);              /* Display minute tens digit in ASCII             */
		  lcd_data((MIN%10)+48);              /* Display minute units digit in ASCII            */
			delay_s(2);                         /* Hold confirmation for ~2 seconds               */

}                                         /* End of update_minut()                          */

/**
 * @brief Prompts for and validates Second (0 - 59) into RTC SEC register.
 */
void update_sec(void){                    /* Begin RTC Second update function               */
 int tsec;                                /* Local second accumulator before committing     */
	j:                                      /* Label 'j' for retry on invalid second          */
    tsec=0;	                              /* Reset local second accumulator to 0            */
	  lcd_cmd(0x01);                        /* Clear LCD display                              */
	lcd_cmd(0x80);                          /* Move LCD cursor to Line 1, Column 0            */
	  lcd_str("enter_sec_0-59");            /* Prompt user to enter second (0-59)             */
	  i=3;                                  /* Set loop count for 2 digits + '#' confirm      */
	  lcd_cmd(0xc0);                        /* Move LCD cursor to Line 2, Column 0            */
	    SEC=0;                              /* Reset RTC SEC register before input            */
	     while(i){                          /* Loop until 2 digits entered or '#' pressed     */
		         k=find_key();                /* Wait for debounced key from keypad             */
				 if(k=='*'){                      /* Check if backspace ('*') key was pressed       */
		    SEC=SEC/10;;                      /* Drop last digit from SEC                       */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to refresh prompt & digits    */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
            lcd_str("enter_sec_0-59");    /* Re-display second prompt on Line 1             */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
			lcd_int_num(SEC);                   /* Display SEC digit on LCD Line 2                */
			continue;		                        /* Skip rest of loop and read next key            */
		  }                                   /* End '*' backspace block                        */
	             if(k=='#' ){               /* Check if confirm ('#') key was pressed         */
			              break;                /* Exit second input loop early                   */
		           }                          /* Close confirm branch                           */
		           else{                      /* Otherwise handle digit or non-digit key        */
		                if((k>='0') && (k<='9') ){ /* Accept numeric digits '0' through '9'     */
		                             lcd_data(k); /* Echo entered digit onto LCD Line 2       */
											         tsec= (tsec*10) + (k - '0'); /* Append digit to tsec     */

   	 i--;                                 /* Decrement remaining digit slot counter         */
		                  }                   /* Close numeric digit branch                     */
		                else{                 /* Else key is non-numeric                        */
		                      continue;       /* Ignore key and read next key                   */
		                     }                /* Close non-numeric ignore branch                */
	               	 }                      /* Close else branch                              */

	              }                         /* End second keypad input while loop             */
			 if( tsec>60){                      /* Check if entered second exceeds 60             */
			  tsec=0;                           /* Reset invalid second accumulator               */
		lcd_cmd(0x01);                        /* Clear LCD display                              */
				 lcd_cmd(0x80);                   /* Move LCD cursor to Line 1, Column 0            */
	  lcd_str("enter valid SEC");           /* Show invalid second error message              */
				 delay_s(2);                      /* Hold error message for ~2 seconds              */
			  goto j;                           /* Jump back to label 'j' to re-enter second      */
			 }                                  /* End second validation check                    */
			  SEC=tsec;                         /* Commit validated second value to RTC SEC reg   */

			 lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
	    lcd_str("SEC updated");             /* Display second update confirmation             */
			lcd_cmd(0xc0);                      /* Move LCD cursor to Line 2, Column 0            */
			lcd_data((SEC/10)+48);              /* Display second tens digit in ASCII             */
		  lcd_data((SEC%10)+48);              /* Display second units digit in ASCII            */
			delay_s(2);                         /* Hold confirmation for ~2 seconds               */

}                                         /* End of update_sec()                            */

/**
 * @brief Displays live RTC time, weekday, and date on the 16x2 LCD.
 */
void print(void){                         /* Begin idle LCD RTC clock display function      */
	     lcd_cmd(0x80);                     /* Set LCD cursor to Line 1, Column 0             */
	    lcd_data((HOUR/10)+48);             /* Display hour tens digit in ASCII               */
	    lcd_data((HOUR%10)+48);             /* Display hour units digit in ASCII              */
	    lcd_data(':');                      /* Display colon separator                        */
	    lcd_data((MIN/10)+48);              /* Display minute tens digit in ASCII             */
	    lcd_data((MIN%10)+48);              /* Display minute units digit in ASCII            */
	    lcd_data(':');                      /* Display colon separator                        */
	    lcd_data((SEC/10)+48);              /* Display second tens digit in ASCII             */
	  	lcd_data((SEC%10)+48);              /* Display second units digit in ASCII            */

	   lcd_cmd(0x89);                       /* Set LCD cursor to Line 1, Column 9             */
	   lcd_str((day[DOW]));                 /* Display weekday name from 2D day[] array       */
	   lcd_cmd(0xc0);                       /* Set LCD cursor to Line 2, Column 0             */
	  lcd_data((DOM/10)+48);                /* Display day-of-month tens digit in ASCII       */
		lcd_data((DOM%10)+48);                /* Display day-of-month units digit in ASCII      */
		lcd_data('/');                        /* Display slash separator                        */
		lcd_data((MONTH/10)+48);              /* Display month tens digit in ASCII              */
		lcd_data((MONTH%10)+48);              /* Display month units digit in ASCII             */
		lcd_data('/');                        /* Display slash separator                        */
		lcd_int_num(YEAR);                    /* Display 4-digit year on Line 2                 */
	   delay_s(1);                          /* Wait ~1 second before next refresh             */
}                                         /* End of print()                                 */

/**
 * @brief Authenticates Admin Mode (pass = 1234) and runs RTC configuration menu.
 */
void menu(void){                          /* Begin EINT1-triggered Admin Menu function      */
	char ch;                                /* Stores selected menu option ('1'..'5')         */
	int cnt=0;                              /* Counter for consecutive wrong admin attempts   */
 	int temp=0,l;                           /* Entered password accumulator & '*' mask helper */
	 i=5;                                   /* Allow up to 4 digits + '#' confirmation        */

      UART0_TXByte("\r\n");               /* Send leading newline over UART0                */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("               ADMIN REQU                  "); /* Log admin request   */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
	    UART0_TXByte("\r\n");               /* Send CR+LF newline                             */
      UART0_TXByte("------------------------------------------"); /* Print UART divider   */

	   lcd_cmd(0x01);                       /* Clear LCD display                              */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
	   lcd_str("ADMIN_MODE");               /* Show Admin Mode banner briefly                 */
	a: lcd_cmd(0x01);                       /* Label 'a' for password retry; clear LCD        */
	   lcd_cmd(0x80);                       /* Move LCD cursor to Line 1, Column 0            */
	 lcd_str("ADMIN_ENT_PASS");             /* Prompt admin to enter password                 */
	 lcd_cmd(0xc0);                         /* Move LCD cursor to Line 2, Column 0            */
	   delay_ms(2);                         /* Short 2 ms delay for LCD cursor settle         */

		 while(i){                            /* Loop while remaining digit slots > 0           */
			      k = find_key();               /* Wait for debounced key from 4x4 keypad         */
				      if(k=='*'){                 /* Check if backspace ('*') key was pressed       */
		    temp=temp/10;                     /* Drop last decimal digit from temp accumulator  */
		    i++;                              /* Restore one remaining input slot               */
			lcd_cmd(0x01);	                    /* Clear LCD screen to redraw prompt & '*' masks  */
	        lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
             lcd_str("ADMIN_ENT_PASS");   /* Re-display admin password prompt               */
	        lcd_cmd(0xc0);                  /* Move LCD cursor to Line 2, Column 0            */
					l=temp;                         /* Copy remaining digits to helper variable l     */
					 	 while(l){                    /* Loop once per remaining entered digit          */
						  lcd_data('*');              /* Print masked '*' character                     */
						 	l/=10;                      /* Shift digits right by one decimal place        */
						 }                            /* End '*' mask redraw loop                       */
			continue;		                        /* Skip rest of loop and read next key            */
		  }                                   /* End '*' backspace block                        */
           if(k=='#'){                    /* Check if confirm ('#') key was pressed         */
						break;                        /* Exit password input loop                       */
					}                               /* Close confirm branch                           */
        if(k>= '0' && k <= '9'){          /* Accept numeric digits '0' through '9' only     */
         lcd_data('*');                   /* Mask entered password digit with '*' on LCD    */
         temp = temp*10 + (k - '0');      /* Append numeric digit to temp accumulator       */
        i--;                              /* Decrement remaining input slot counter         */
       }                                  /* Close numeric digit check                      */
		 }                                    /* End admin password keypad input loop           */

     if(temp==pass){                      /* Verify entered password matches pass (1234)    */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("ENTER ADMIN MODE ");    /* Log successful Admin Mode authentication       */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
		      	lcd_cmd(0x01);                /* Clear LCD display                              */
			    lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
      UART0_TXByte("\r\n");               /* Send CR+LF newline                             */
	  UART0_TXByte("old");                  /* Label pre-edit RTC snapshot as "old"           */
	  UART0_TXByte("\r\n");                 /* Send CR+LF newline                             */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
	    UART0_TXByte("\r\n");               /* Send CR+LF newline                             */
      UART0_TXByte("------------------------------------------"); /* Print UART divider   */
      UART0_TXByte("\r\n");               /* Send CR+LF newline                             */
UART0_TXByte("TIME:");                    /* Send "TIME:" label over UART0                  */
UART0_Char((HOUR/10)+48);                 /* Send RTC hour tens digit in ASCII              */
UART0_Char((HOUR%10)+48);                 /* Send RTC hour units digit in ASCII             */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((MIN/10)+48);                  /* Send RTC minute tens digit in ASCII            */
UART0_Char((MIN%10)+48);                  /* Send RTC minute units digit in ASCII           */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((SEC/10)+48);                  /* Send RTC second tens digit in ASCII            */
UART0_Char((SEC%10)+48);                  /* Send RTC second units digit in ASCII           */
UART0_TXByte("\r\n");                     /* End TIME line with CR+LF                       */
UART0_TXByte("DATE:");                    /* Send "DATE:" label over UART0                  */
UART0_Char((DOM/10)+48);                  /* Send RTC day-of-month tens digit in ASCII      */
UART0_Char((DOM%10)+48);                  /* Send RTC day-of-month units digit in ASCII     */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((MONTH/10)+48);                /* Send RTC month tens digit in ASCII             */
UART0_Char((MONTH%10)+48);                /* Send RTC month units digit in ASCII            */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((YEAR/1000)+48);               /* Send RTC year thousands digit in ASCII         */
UART0_Char(((YEAR/100)%10)+48);           /* Send RTC year hundreds digit in ASCII          */
UART0_Char(((YEAR/10)%10)+48);            /* Send RTC year tens digit in ASCII              */
UART0_Char((YEAR%10)+48);                 /* Send RTC year units digit in ASCII             */
UART0_TXByte("\r\n");                     /* End DATE line with CR+LF                       */
UART0_TXByte("DAY:");                     /* Send "DAY:" label over UART0                   */
switch(DOW)                               /* Map RTC DOW (0-6) to 3-letter weekday string   */
{                                         /* Open weekday switch                            */
    case 0: UART0_TXByte("SUN"); break;   /* DOW 0 -> Transmit "SUN" and break              */
    case 1: UART0_TXByte("MON"); break;   /* DOW 1 -> Transmit "MON" and break              */
    case 2: UART0_TXByte("TUE"); break;   /* DOW 2 -> Transmit "TUE" and break              */
    case 3: UART0_TXByte("WED"); break;   /* DOW 3 -> Transmit "WED" and break              */
    case 4: UART0_TXByte("THU"); break;   /* DOW 4 -> Transmit "THU" and break              */
    case 5: UART0_TXByte("FRI"); break;   /* DOW 5 -> Transmit "FRI" and break              */
    case 6: UART0_TXByte("SAT"); break;   /* DOW 6 -> Transmit "SAT" and break              */
}                                         /* Close weekday switch                           */
	  UART0_TXByte("\r\n");                 /* End DAY line with CR+LF                        */
	  UART0_TXByte("------------------------------------------"); /* Print UART divider   */
	    UART0_TXByte("\r\n");               /* Send CR+LF newline                             */

				 lcd_cmd(0x01);                   /* Clear LCD display                              */
			    lcd_cmd(0x80);                  /* Move LCD cursor to Line 1, Column 0            */
		        lcd_str("correct_pass");      /* Display password verified confirmation on LCD  */

				cnt=0;                            /* Reset failed password attempt counter          */
		 	     delay_s(1);                      /* Hold confirmation for ~1 second                */

		 }                                    /* Close valid password branch                    */
     else{                                /* Else entered admin password is incorrect       */

	         temp=0;                        /* Reset password accumulator for next try        */
			 cnt++;                             /* Increment failed attempt counter               */
			 lcd_cmd(0x01);                     /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
		     lcd_str("wrong_pass");           /* Display wrong password prefix                  */
			 lcd_data(cnt+48);                  /* Display failure count ('1'..'3') in ASCII      */
			 lcd_str("time");                   /* Append "time" suffix                           */
			 delay_s(1);                        /* Hold wrong password message for ~1 second      */
			 if(cnt==3){                        /* Check if 3 consecutive failures occurred       */
			  lcd_cmd(0x01);                    /* Clear LCD display                              */
			 lcd_cmd(0x80);                     /* Move LCD cursor to Line 1, Column 0            */
			 UART0_TXByte("------------------------------------------"); /* Print UART divider*/
		     lcd_str("authantication fail");  /* Display authentication failure on LCD          */
			 UART0_TXByte("\r\n");              /* Send CR+LF newline                             */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
UART0_TXByte("TIME:");                    /* Send "TIME:" label over UART0                  */
UART0_Char((HOUR/10)+48);                 /* Send RTC hour tens digit in ASCII              */
UART0_Char((HOUR%10)+48);                 /* Send RTC hour units digit in ASCII             */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((MIN/10)+48);                  /* Send RTC minute tens digit in ASCII            */
UART0_Char((MIN%10)+48);                  /* Send RTC minute units digit in ASCII           */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((SEC/10)+48);                  /* Send RTC second tens digit in ASCII            */
UART0_Char((SEC%10)+48);                  /* Send RTC second units digit in ASCII           */
UART0_TXByte("\r\n");                     /* End TIME line with CR+LF                       */
UART0_TXByte("DATE:");                    /* Send "DATE:" label over UART0                  */
UART0_Char((DOM/10)+48);                  /* Send RTC day-of-month tens digit in ASCII      */
UART0_Char((DOM%10)+48);                  /* Send RTC day-of-month units digit in ASCII     */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((MONTH/10)+48);                /* Send RTC month tens digit in ASCII             */
UART0_Char((MONTH%10)+48);                /* Send RTC month units digit in ASCII            */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((YEAR/1000)+48);               /* Send RTC year thousands digit in ASCII         */
UART0_Char(((YEAR/100)%10)+48);           /* Send RTC year hundreds digit in ASCII          */
UART0_Char(((YEAR/10)%10)+48);            /* Send RTC year tens digit in ASCII              */
UART0_Char((YEAR%10)+48);                 /* Send RTC year units digit in ASCII             */
UART0_TXByte("\r\n");                     /* End DATE line with CR+LF                       */
UART0_TXByte("DAY:");                     /* Send "DAY:" label over UART0                   */
switch(DOW)                               /* Map RTC DOW (0-6) to 3-letter weekday string   */
{                                         /* Open weekday switch                            */
    case 0: UART0_TXByte("SUN"); break;   /* DOW 0 -> Transmit "SUN" and break              */
    case 1: UART0_TXByte("MON"); break;   /* DOW 1 -> Transmit "MON" and break              */
    case 2: UART0_TXByte("TUE"); break;   /* DOW 2 -> Transmit "TUE" and break              */
    case 3: UART0_TXByte("WED"); break;   /* DOW 3 -> Transmit "WED" and break              */
    case 4: UART0_TXByte("THU"); break;   /* DOW 4 -> Transmit "THU" and break              */
    case 5: UART0_TXByte("FRI"); break;   /* DOW 5 -> Transmit "FRI" and break              */
    case 6: UART0_TXByte("SAT"); break;   /* DOW 6 -> Transmit "SAT" and break              */
}                                         /* Close weekday switch                           */
UART0_TXByte("\r\n");                     /* End DAY line with CR+LF                        */
UART0_TXByte("AUTHANTICATION FAIL");      /* Log authentication failure over UART0          */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
 return;                                  /* Exit Admin Mode after 3 failed attempts        */

			 }                                  /* End 3-failure check                            */
			 delay_s(1);                        /* Pause ~1 second before retry                   */
			 i=5;                               /* Reset keypad digit slot count                  */
			 goto a;                            /* Jump back to label 'a' to re-prompt password   */
		 }                                    /* Close wrong password branch                    */

while(1){                                 /* Infinite Admin Mode configuration menu loop    */

	lcd_cmd(0x01);                          /* Clear LCD display                              */
	lcd_cmd(0x80);                          /* Move LCD cursor to Line 1, Column 0            */
	lcd_str("1=rtc 2=day 3=exi");           /* Display menu options 1, 2, 3 on Line 1         */
	lcd_cmd(0xc0);                          /* Move LCD cursor to Line 2, Column 0            */
	lcd_str("4=date 5=time");               /* Display menu options 4, 5 on Line 2            */
	ch=find_key();                          /* Wait for menu option key from keypad           */

		switch(ch){                           /* Dispatch action based on pressed key           */
			case '1': update_RTC();             /* Option '1': Update full RTC (Day/Time/Date)    */
			          break;                    /* Return to Admin Menu                           */
		  case    '2':   update_day();        /* Option '2': Update Day of Week only            */
			           break;                   /* Return to Admin Menu                           */
			case '3':                           /* Option '3': Log new RTC and exit Admin Mode    */

UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
UART0_TXByte("new");                      /* Label post-edit RTC snapshot as "new"          */
	                 UART0_TXByte("\r\n");  /* Send CR+LF newline                             */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
  UART0_TXByte("\r\n");                   /* Send CR+LF newline                             */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
UART0_TXByte("TIME:");                    /* Send "TIME:" label over UART0                  */
UART0_Char((HOUR/10)+48);                 /* Send updated RTC hour tens digit in ASCII      */
UART0_Char((HOUR%10)+48);                 /* Send updated RTC hour units digit in ASCII     */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((MIN/10)+48);                  /* Send updated RTC minute tens digit in ASCII    */
UART0_Char((MIN%10)+48);                  /* Send updated RTC minute units digit in ASCII   */
UART0_Char(':');                          /* Send colon separator                           */
UART0_Char((SEC/10)+48);                  /* Send updated RTC second tens digit in ASCII    */
UART0_Char((SEC%10)+48);                  /* Send updated RTC second units digit in ASCII   */
UART0_TXByte("\r\n");                     /* End TIME line with CR+LF                       */
UART0_TXByte("DATE:");                    /* Send "DATE:" label over UART0                  */
UART0_Char((DOM/10)+48);                  /* Send updated RTC day-of-month tens digit       */
UART0_Char((DOM%10)+48);                  /* Send updated RTC day-of-month units digit      */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((MONTH/10)+48);                /* Send updated RTC month tens digit              */
UART0_Char((MONTH%10)+48);                /* Send updated RTC month units digit             */
UART0_Char('/');                          /* Send slash separator                           */
UART0_Char((YEAR/1000)+48);               /* Send updated RTC year thousands digit          */
UART0_Char(((YEAR/100)%10)+48);           /* Send updated RTC year hundreds digit           */
UART0_Char(((YEAR/10)%10)+48);            /* Send updated RTC year tens digit               */
UART0_Char((YEAR%10)+48);                 /* Send updated RTC year units digit              */
UART0_TXByte("\r\n");                     /* End DATE line with CR+LF                       */
UART0_TXByte("DAY:");                     /* Send "DAY:" label over UART0                   */
switch(DOW)                               /* Map updated DOW (0-6) to 3-letter weekday      */
{                                         /* Open weekday switch                            */
    case 0: UART0_TXByte("SUN"); break;   /* DOW 0 -> Transmit "SUN" and break              */
    case 1: UART0_TXByte("MON"); break;   /* DOW 1 -> Transmit "MON" and break              */
    case 2: UART0_TXByte("TUE"); break;   /* DOW 2 -> Transmit "TUE" and break              */
    case 3: UART0_TXByte("WED"); break;   /* DOW 3 -> Transmit "WED" and break              */
    case 4: UART0_TXByte("THU"); break;   /* DOW 4 -> Transmit "THU" and break              */
    case 5: UART0_TXByte("FRI"); break;   /* DOW 5 -> Transmit "FRI" and break              */
    case 6: UART0_TXByte("SAT"); break;   /* DOW 6 -> Transmit "SAT" and break              */
}                                         /* Close weekday switch                           */
UART0_TXByte("\r\n");                     /* End DAY line with CR+LF                        */
UART0_TXByte("------------------------------------------"); /* Print UART divider       */
UART0_TXByte("\r\n");                     /* Send CR+LF newline                             */
								 delay_s(1);              /* Wait ~1 second before exiting Admin Mode       */
			          return ;                  /* Return from menu() back to EINT1 ISR           */
			case '4' : update_dates();          /* Option '4': Update Date (Year/Month/DOM)       */
			          break;                    /* Return to Admin Menu                           */
			case '5': update_time();            /* Option '5': Update Time (Hour/Min/Sec)         */
			          break;                    /* Return to Admin Menu                           */
			default :       lcd_cmd(0x01);      /* Invalid option: clear LCD display              */
	            	    	lcd_cmd(0x80);    /* Move LCD cursor to Line 1, Column 0            */
				            lcd_str("enter valid input"); /* Show invalid menu key error message   */
		   }                                  /* End menu option switch                         */
		}                                     /* End Admin Menu infinite while loop             */
}                                         /* End of menu()                                  */
