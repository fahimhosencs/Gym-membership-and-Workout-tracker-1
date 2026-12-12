#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

/* Return current system date */
Date getCurrentDate(void) {
    time_t t = time(NULL);
    struct tm tm_info;
#if defined(_WIN32)
    localtime_s(&tm_info, &t);
#else
    localtime_r(&t, &tm_info);
#endif

    Date d;
    d.day = tm_info.tm_mday;
    d.month = tm_info.tm_mon + 1;
    d.year = tm_info.tm_year + 1900;
    return d;
}

/* Leap year test */
bool isLeapYear(int year) {
    if (year % 400 == 0) return true;
    if (year % 100 == 0) return false;
    return (year % 4 == 0);
}

/* Get days in a specific month */
int getDaysInMonth(int month, int year) {
    static const int daysPerMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12) return 0;
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return daysPerMonth[month - 1];
}

/* Validate date */
bool isValidDate(Date d) {
    if (d.year < 1900 || d.year > 2100) return false;
    if (d.month < 1 || d.month > 12) return false;
    int maxDays = getDaysInMonth(d.month, d.year);
    if (d.day < 1 || d.day > maxDays) return false;
    return true;
}

/* Format date as YYYY-MM-DD */
void formatDate(Date d, char *buffer) {
    if (!buffer) return;
    sprintf(buffer, "%04d-%02d-%02d", d.year, d.month, d.day);
}

/* Compare two dates: -1 if d1 < d2, 0 if equal, 1 if d1 > d2 */
int compareDates(Date d1, Date d2) {
    if (d1.year != d2.year) {
        return (d1.year < d2.year) ? -1 : 1;
    }
    if (d1.month != d2.month) {
        return (d1.month < d2.month) ? -1 : 1;
    }
    if (d1.day != d2.day) {
        return (d1.day < d2.day) ? -1 : 1;
    }
    return 0;
}

/* Add months to date, properly handling month ends and leap years */
Date addMonthsToDate(Date start, int months) {
    Date result = start;
    int totalMonths = (result.year * 12) + (result.month - 1) + months;
    result.year = totalMonths / 12;
    result.month = (totalMonths % 12) + 1;

    int maxDays = getDaysInMonth(result.month, result.year);
    if (result.day > maxDays) {
        result.day = maxDays;
    }
    return result;
}

/* Helper to convert date to Julian-like day number for distance calculation */
static long dateToDayNumber(Date d) {
    long m = (d.month + 9) % 12;
    long y = d.year - m / 10;
    return 365 * y + y / 4 - y / 100 + y / 400 + (m * 306 + 5) / 10 + (d.day - 1);
}

/* Returns difference in days (d2 - d1) */
int daysBetweenDates(Date d1, Date d2) {
    return (int)(dateToDayNumber(d2) - dateToDayNumber(d1));
}

/* Clear console */
void clearScreen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Navigation request shared by console screens. */
int navigationRequest = 0;

/* Display a separate navigation section for every result screen. */
void printNavigationOptions(void) {
    printf("\n--- Navigation ---\n 0. Previous Section\n 9. Return to Main Menu\n");
}

/* Enter continues, 0/B returns, and 9/M opens the main menu. */
void pauseScreen(void) {
    char input[32];
    printNavigationOptions();
    printf("Select navigation option, or press Enter to continue: ");
    if (!fgets(input, sizeof(input), stdin)) return;
    trimWhitespace(input);
    if (strcmp(input, "0") == 0 || strcmp(input, "b") == 0 || strcmp(input, "B") == 0) {
        navigationRequest = 1;
    } else if (strcmp(input, "9") == 0 || strcmp(input, "m") == 0 || strcmp(input, "M") == 0) {
        navigationRequest = 2;
    }
}

/* Trim leading and trailing whitespace */
void trimWhitespace(char *str) {
    if (!str) return;
    char *start = str;
    while (isspace((unsigned char)*start)) {
        start++;
    }
    if (*start == '\0') {
        *str = '\0';
        return;
    }
    char *end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) {
        end--;
    }
    *(end + 1) = '\0';
    if (start != str) {
        memmove(str, start, (size_t)(end - start + 2));
    }
}

/* Safe string input with trim and length validation */
bool getStringInput(const char *prompt, char *dest, int maxLen, bool allowEmpty) {
    char buffer[256];
    if (!dest || maxLen <= 0) return false;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            return false;
        }
        if (!strchr(buffer, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Error: Input is too long. Please try again.\n");
            continue;
        }
        trimWhitespace(buffer);
        if (strlen(buffer) == 0) {
            if (allowEmpty) {
                dest[0] = '\0';
                return true;
            }
            printf("Error: Input cannot be empty. Please try again.\n");
            continue;
        }
        if ((int)strlen(buffer) >= maxLen) {
            printf("Error: Input exceeds maximum allowed length of %d characters.\n", maxLen - 1);
            continue;
        }
        strncpy(dest, buffer, maxLen - 1);
        dest[maxLen - 1] = '\0';
        return true;
    }
}

/* Safe integer input with range check */
int getIntInput(const char *prompt, int minVal, int maxVal) {
    char buffer[64];
    int value;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            return minVal;
        }
        if (!strchr(buffer, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Error: Input is too long. Please try again.\n");
            continue;
        }
        trimWhitespace(buffer);
        if (strlen(buffer) == 0) {
            printf("Error: Please enter a valid number.\n");
            continue;
        }
        char *endptr;
        errno = 0;
        long parsed = strtol(buffer, &endptr, 10);
        if (endptr == buffer || errno == ERANGE || *endptr != '\0') {
            printf("Error: Invalid numeric input. Please enter digits only.\n");
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            printf("Error: Value must be between %d and %d.\n", minVal, maxVal);
            continue;
        }
        value = (int)parsed;
        break;
    }
    return value;
}

/* Read a menu choice. Press B to return to the previous menu. */
int getMenuChoice(const char *prompt, int minVal, int maxVal) {
    char buffer[64];
    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            return -1;
        }
        if (!strchr(buffer, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Invalid choice. Input is too long.\\n");
            continue;
        }
        trimWhitespace(buffer);
        if ((buffer[0] == 'b' || buffer[0] == 'B' || buffer[0] == '0') && buffer[1] == '\0') return -1;
        if ((buffer[0] == 'm' || buffer[0] == 'M' || buffer[0] == '9') && buffer[1] == '\0') return -2;
        if (buffer[0] == '\0') {
            printf("Enter a menu number, 0 for Previous Section, or 9 for Main Menu.\n");
            continue;
        }
        char *endptr;
        errno = 0;
        long parsed = strtol(buffer, &endptr, 10);
        if (endptr == buffer || errno == ERANGE || *endptr != '\0' ||
            parsed < minVal || parsed > maxVal) {
            printf("Invalid choice. Enter %d-%d, 0 for Previous Section, or 9 for Main Menu.\n", minVal, maxVal);
            continue;
        }
        return (int)parsed;
    }
}

/* Safe double input with range check */
double getDoubleInput(const char *prompt, double minVal, double maxVal) {
    char buffer[64];
    double value;
    while (1) {
        printf("%s", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            return minVal;
        }
        if (!strchr(buffer, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Error: Input is too long. Please try again.\\n");
            continue;
        }
        trimWhitespace(buffer);
        if (strlen(buffer) == 0) {
            printf("Error: Please enter a valid number.\n");
            continue;
        }
        char *endptr;
        errno = 0;
        value = strtod(buffer, &endptr);
        if (endptr == buffer || errno == ERANGE || *endptr != '\0' || !isfinite(value)) {
            printf("Error: Invalid numeric input. Please enter a valid decimal number.\n");
            continue;
        }
        if (value < minVal || value > maxVal) {
            printf("Error: Value must be between %.2f and %.2f.\n", minVal, maxVal);
            continue;
        }
        break;
    }
    return value;
}

/* Safe Date input in YYYY-MM-DD or DD-MM-YYYY format */
bool getDateInput(const char *prompt, Date *outDate) {
    char buffer[64];
    if (!outDate) return false;
    while (1) {
        printf("%s (YYYY-MM-DD, or leave blank for today): ", prompt);
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            return false;
        }
        if (!strchr(buffer, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            printf("Error: Date input is too long.\\n");
            continue;
        }
        trimWhitespace(buffer);
        if (strlen(buffer) == 0) {
            *outDate = getCurrentDate();
            return true;
        }
        int y, m, d, consumed = 0;
        if (sscanf(buffer, "%d-%d-%d%n", &y, &m, &d, &consumed) == 3 &&
            buffer[consumed] == '\0') {
            Date temp = { d, m, y };
            if (isValidDate(temp)) {
                *outDate = temp;
                return true;
            }
        }
        /* Also allow DD/MM/YYYY, but reject trailing characters. */
        consumed = 0;
        if (sscanf(buffer, "%d/%d/%d%n", &d, &m, &y, &consumed) == 3 &&
            buffer[consumed] == '\0') {
            Date temp = { d, m, y };
            if (isValidDate(temp)) {
                *outDate = temp;
                return true;
            }
        }
        printf("Error: Invalid date! Please format as YYYY-MM-DD (e.g. 2026-11-19).\n");
    }
}

/* Masked password reader */
void getPasswordInput(const char *prompt, char *dest, int maxLen) {
    if (!dest || maxLen <= 0) return;
    dest[0] = '\0';
    printf("%s", prompt);
#ifdef _WIN32
    int idx = 0;
    int ch;
    while ((ch = _getch()) != '\r' && ch != '\n' && ch != EOF) {
        if (ch == '\b') { /* Backspace */
            if (idx > 0) {
                idx--;
                printf("\b \b");
            }
        } else if (idx < maxLen - 1 && isprint(ch)) {
            dest[idx++] = (char)ch;
            printf("*");
        }
    }
    dest[idx] = '\0';
    printf("\n");
#else
    /* Fallback for non-windows */
    if (fgets(dest, maxLen, stdin)) {
        if (!strchr(dest, '\n') && !feof(stdin)) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) { }
            dest[0] = '\0';
        } else {
            size_t length = strlen(dest);
            while (length > 0 &&
                   (dest[length - 1] == '\n' || dest[length - 1] == '\r')) {
                dest[--length] = '\0';
            }
        }
    }
#endif
}
