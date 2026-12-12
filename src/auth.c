#include "auth.h"
#include "utils.h"

/* Ensure admin password file exists, default to 'admin123' if not */
void initAdminPassword(void) {
    FILE *fp = fopen(ADMIN_PASS_FILE, "rb");
    if (!fp) {
        fp = fopen(ADMIN_PASS_FILE, "wb");
        if (fp) {
            char defaultPass[] = DEFAULT_ADMIN_PASSWORD;
            fwrite(defaultPass, sizeof(char), sizeof(defaultPass), fp);
            fclose(fp);
        }
    } else {
        fclose(fp);
    }
}

/* Verify entered password against saved password */
bool verifyAdminPassword(const char *inputPassword) {
    FILE *fp = fopen(ADMIN_PASS_FILE, "rb");
    char storedPass[64] = {0};
    if (!fp) {
        /* Fall back to default password if file read fails */
        return (strcmp(inputPassword, DEFAULT_ADMIN_PASSWORD) == 0);
    }
    fread(storedPass, sizeof(char), sizeof(storedPass) - 1, fp);
    fclose(fp);
    trimWhitespace(storedPass);
    return (strcmp(inputPassword, storedPass) == 0);
}

/* Change password */
bool changeAdminPassword(void) {
    char currentPass[64];
    getPasswordInput("Enter current admin password: ", currentPass, sizeof(currentPass));
    if (!verifyAdminPassword(currentPass)) {
        printf("\n[-] Authentication failed! Current password incorrect.\n");
        return false;
    }

    char newPass[64];
    char confirmPass[64];
    getPasswordInput("Enter new admin password (min 4 characters): ", newPass, sizeof(newPass));
    if (strlen(newPass) < 4) {
        printf("\n[-] Password too short! Must be at least 4 characters.\n");
        return false;
    }

    getPasswordInput("Confirm new admin password: ", confirmPass, sizeof(confirmPass));
    if (strcmp(newPass, confirmPass) != 0) {
        printf("\n[-] Passwords do not match!\n");
        return false;
    }

    FILE *fp = fopen(ADMIN_PASS_FILE, "wb");
    if (!fp) {
        printf("\n[-] Error: Failed to write to password storage file.\n");
        return false;
    }
    fwrite(newPass, sizeof(char), strlen(newPass) + 1, fp);
    fclose(fp);

    printf("\n[+] Admin password changed successfully!\n");
    return true;
}

/* Prompt login dialog with up to 3 attempts */
bool promptAdminLogin(void) {
    initAdminPassword();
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
        } else {
            attempts--;
            if (attempts > 0) {
                printf("[-] Invalid password. Remaining attempts: %d\n", attempts);
            } else {
                printf("[-] Too many failed attempts. Returning to Main Menu.\n");
            }
        }
    }
    return false;
}
