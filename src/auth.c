#include "auth.h"
#include "utils.h"

/*
 * Passwords are still stored as plain text for compatibility with existing
 * project data. This is not suitable for production use; use a salted
 * password-hashing library before deploying the application.
 */

/* Create the default password file only when it does not already exist. */
void initAdminPassword(void) {
    FILE *fp = fopen(ADMIN_PASS_FILE, "rb");
    if (fp) {
        fclose(fp);
        return;
    }

    fp = fopen(ADMIN_PASS_FILE, "wb");
    if (!fp) {
        return;
    }

    {
        const char defaultPass[] = DEFAULT_ADMIN_PASSWORD;
        bool writeOk = (fwrite(defaultPass, 1, sizeof(defaultPass), fp) == sizeof(defaultPass));
        bool closeOk = (fclose(fp) == 0);
        if (!writeOk || !closeOk) {
            /* A partial file must never be treated as a valid credential. */
            remove(ADMIN_PASS_FILE);
        }
    }
}

/* Read and verify one complete, NUL-terminated password file. */
bool verifyAdminPassword(const char *inputPassword) {
    FILE *fp;
    char storedPass[64] = {0};
    size_t bytesRead;
    int extraByte;
    bool readOk;
    bool closeOk;
    size_t i;

    if (!inputPassword || inputPassword[0] == '\0') {
        return false;
    }

    fp = fopen(ADMIN_PASS_FILE, "rb");
    if (!fp) {
        /* Fail closed: an unreadable/missing file must not grant default access. */
        return false;
    }

    bytesRead = fread(storedPass, 1, sizeof(storedPass), fp);
    readOk = (ferror(fp) == 0);
    extraByte = fgetc(fp);
    closeOk = (fclose(fp) == 0);

    if (!readOk || !closeOk || extraByte != EOF ||
        bytesRead < 2 || bytesRead >= sizeof(storedPass) ||
        storedPass[bytesRead - 1] != '\0') {
        return false;
    }

    /* Reject embedded NUL bytes and malformed trailing data. */
    for (i = 0; i + 1 < bytesRead; ++i) {
        if (storedPass[i] == '\0') {
            return false;
        }
    }

    trimWhitespace(storedPass);
    return (storedPass[0] != '\0' &&
            strcmp(inputPassword, storedPass) == 0);
}

/* Change password after verifying the current credential. */
bool changeAdminPassword(void) {
    char currentPass[64] = {0};
    char newPass[64] = {0};
    char confirmPass[64] = {0};
    FILE *fp;
    bool writeOk;
    bool closeOk;

    getPasswordInput("Enter current admin password: ", currentPass, sizeof(currentPass));
    if (!verifyAdminPassword(currentPass)) {
        printf("\n[-] Authentication failed! Current password incorrect.\n");
        return false;
    }

    getPasswordInput("Enter new admin password (min 8 characters): ", newPass, sizeof(newPass));
    if (strlen(newPass) < 8) {
        printf("\n[-] Password too short! Must be at least 8 characters.\n");
        return false;
    }

    getPasswordInput("Confirm new admin password: ", confirmPass, sizeof(confirmPass));
    if (strcmp(newPass, confirmPass) != 0) {
        printf("\n[-] Passwords do not match!\n");
        return false;
    }

    fp = fopen(ADMIN_PASS_FILE, "wb");
    if (!fp) {
        printf("\n[-] Error: Failed to write to password storage file.\n");
        return false;
    }

    writeOk = (fwrite(newPass, 1, strlen(newPass) + 1, fp) == strlen(newPass) + 1);
    closeOk = (fclose(fp) == 0);
    if (!writeOk || !closeOk) {
        printf("\n[-] Error: Password could not be saved completely.\n");
        return false;
    }

    printf("\n[+] Admin password changed successfully!\n");
    return true;
}

/* Prompt login dialog with up to 3 attempts. */
bool promptAdminLogin(void) {
    char password[64];
    int attempts = 3;

    printf("\n========================================\n");
    printf("           ADMIN AUTHENTICATION         \n");
    printf("========================================\n");
    printNavigationOptions();
    printf("Choose 0 or 9 to return to the Main Menu.\n\n");

    while (attempts > 0) {
        getPasswordInput("Enter Admin Password (0/9 = Main Menu): ", password, sizeof(password));
        if (strcmp(password, "0") == 0 || strcmp(password, "9") == 0 ||
            strcmp(password, "B") == 0 || strcmp(password, "b") == 0 ||
            strcmp(password, "M") == 0 || strcmp(password, "m") == 0) {
            printf("\nReturning to Main Menu...\n");
            return false;
        }

        if (verifyAdminPassword(password)) {
            printf("\n[+] Access Granted! Welcome Admin.\n");
            return true;
        }

        attempts--;
        if (attempts > 0) {
            printf("[-] Invalid password. Remaining attempts: %d\n", attempts);
        } else {
            printf("[-] Too many failed attempts. Returning to Main Menu.\n");
        }
    }

    return false;
}
