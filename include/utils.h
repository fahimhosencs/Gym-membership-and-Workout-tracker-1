#ifndef UTILS_H
#define UTILS_H

#include "common.h"

/* Date Functions */
Date getCurrentDate(void);
bool isLeapYear(int year);
int getDaysInMonth(int month, int year);
bool isValidDate(Date d);
void formatDate(Date d, char *buffer);
int compareDates(Date d1, Date d2);
Date addMonthsToDate(Date start, int months);
int daysBetweenDates(Date d1, Date d2);

/* Input Validation & Console Utilities */
void clearScreen(void);
void pauseScreen(void);
void printNavigationOptions(void);

/* Navigation requests: 0=none, 1=back, 2=main menu. */
extern int navigationRequest;
void trimWhitespace(char *str);
bool getStringInput(const char *prompt, char *dest, int maxLen, bool allowEmpty);
int getIntInput(const char *prompt, int minVal, int maxVal);
int getMenuChoice(const char *prompt, int minVal, int maxVal);
double getDoubleInput(const char *prompt, double minVal, double maxVal);
bool getDateInput(const char *prompt, Date *outDate);
void getPasswordInput(const char *prompt, char *dest, int maxLen);

#endif /* UTILS_H */
