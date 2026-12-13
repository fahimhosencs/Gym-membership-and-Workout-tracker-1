#include "auth.h"
#include "utils.h"

#include <errno.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#include <openssl/rand.h>
#endif

#define PASSWORD_ITERATIONS 210000U
#define PASSWORD_SALT_BYTES 16
#define PASSWORD_HASH_BYTES 32
#define PASSWORD_RECORD_SIZE 192

static bool derivePasswordHash(const char *password,
                               const unsigned char *salt,
                               unsigned int iterations,
                               unsigned char *hash) {
#ifdef _WIN32
    BCRYPT_ALG_HANDLE algorithm = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (status < 0) return false;
    status = BCryptDeriveKeyPBKDF2(
        algorithm, (PUCHAR)password, (ULONG)strlen(password),
        (PUCHAR)salt, PASSWORD_SALT_BYTES, iterations,
        hash, PASSWORD_HASH_BYTES, 0);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return status >= 0;
#else
    return PKCS5_PBKDF2_HMAC(password, (int)strlen(password),
        salt, PASSWORD_SALT_BYTES, (int)iterations,
        EVP_sha256(), PASSWORD_HASH_BYTES, hash) == 1;
#endif
}

static bool generateSalt(unsigned char *salt) {
#ifdef _WIN32
    return BCryptGenRandom(NULL, salt, PASSWORD_SALT_BYTES,
                           BCRYPT_USE_SYSTEM_PREFERRED_RNG) >= 0;
#else
    return RAND_bytes(salt, PASSWORD_SALT_BYTES) == 1;
#endif
}

static void bytesToHex(const unsigned char *bytes, size_t length, char *hex) {
    static const char digits[] = "0123456789abcdef";
    for (size_t i = 0; i < length; ++i) {
        hex[i * 2] = digits[bytes[i] >> 4];
        hex[i * 2 + 1] = digits[bytes[i] & 0x0f];
    }
    hex[length * 2] = '\0';
}

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool hexToBytes(const char *hex, unsigned char *bytes, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        int high = hexValue(hex[i * 2]);
        int low = hexValue(hex[i * 2 + 1]);
        if (high < 0 || low < 0) return false;
        bytes[i] = (unsigned char)((high << 4) | low);
    }
    return hex[length * 2] == '\0';
}

static bool constantTimeEqual(const unsigned char *a,
                              const unsigned char *b, size_t length) {
    unsigned char difference = 0;
    for (size_t i = 0; i < length; ++i) difference |= (unsigned char)(a[i] ^ b[i]);
    return difference == 0;
}

/* The password file contains PBKDF2-HMAC-SHA256 records, never new plaintext. */
bool initAdminPassword(void) {
    FILE *fp = fopen(ADMIN_PASS_FILE, "rb");
    if (!fp) return false;
    int firstByte = fgetc(fp);
    bool readable = firstByte != EOF && ferror(fp) == 0;
    return fclose(fp) == 0 && readable;
}

bool setAdminPassword(const char *password) {
    unsigned char salt[PASSWORD_SALT_BYTES];
    unsigned char hash[PASSWORD_HASH_BYTES];
    char saltHex[PASSWORD_SALT_BYTES * 2 + 1];
    char hashHex[PASSWORD_HASH_BYTES * 2 + 1];
    char record[PASSWORD_RECORD_SIZE];
    FILE *fp;
    char temporaryPath[sizeof(ADMIN_PASS_FILE) + 8];
    bool ok;

    /* Setup/change flows enforce 12 characters; this also permits safe rehashing
       of older legacy credentials during the one-time migration. */
    if (!password || password[0] == '\0' || strlen(password) >= 64) return false;
    if (!generateSalt(salt) ||
        !derivePasswordHash(password, salt, PASSWORD_ITERATIONS, hash)) {
        return false;
    }

    bytesToHex(salt, sizeof(salt), saltHex);
    bytesToHex(hash, sizeof(hash), hashHex);
    if (snprintf(record, sizeof(record), "PBKDF2_SHA256$%u$%s$%s\n",
                 PASSWORD_ITERATIONS, saltHex, hashHex) >= (int)sizeof(record)) {
        return false;
    }

    snprintf(temporaryPath, sizeof(temporaryPath), "%s.tmp", ADMIN_PASS_FILE);
    fp = fopen(temporaryPath, "wb");
    if (!fp) return false;
    ok = fwrite(record, 1, strlen(record), fp) == strlen(record);
    if (fflush(fp) != 0) ok = false;
    if (fclose(fp) != 0) ok = false;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(temporaryPath, ADMIN_PASS_FILE,
                         MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        ok = rename(temporaryPath, ADMIN_PASS_FILE) == 0;
#endif
    }
    if (!ok) remove(temporaryPath);

    memset(salt, 0, sizeof(salt));
    memset(hash, 0, sizeof(hash));
    memset(record, 0, sizeof(record));
    return ok;
}

/* First-run setup; called by the CLI only. */
bool setupAdminPassword(void) {
    char password[64] = {0};
    char confirmation[64] = {0};
    bool ok = false;

    printf("\nNo administrator credential was found. Create one now.\n");
    getPasswordInput("Create admin password (12-63 characters): ", password, sizeof(password));
    getPasswordInput("Confirm admin password: ", confirmation, sizeof(confirmation));

    if (strcmp(password, confirmation) != 0) {
        printf("\n[-] Passwords do not match. Setup was cancelled.\n");
    } else if (strlen(password) < 12) {
        printf("\n[-] Password must contain at least 12 characters.\n");
    } else {
        ok = setAdminPassword(password);
        if (ok) printf("\n[+] Administrator password created securely.\n");
        else printf("\n[-] Could not securely save the administrator password.\n");
    }

    memset(password, 0, sizeof(password));
    memset(confirmation, 0, sizeof(confirmation));
    return ok;
}

/* Verify a PBKDF2 record; migrate a valid legacy plaintext credential on login. */
bool verifyAdminPassword(const char *inputPassword) {
    FILE *fp;
    char stored[PASSWORD_RECORD_SIZE] = {0};
    size_t bytesRead;
    int extraByte;
    bool readError;
    bool closeOk;

    if (!inputPassword || inputPassword[0] == '\0') return false;
    fp = fopen(ADMIN_PASS_FILE, "rb");
    if (!fp) return false;

    bytesRead = fread(stored, 1, sizeof(stored) - 1, fp);
    extraByte = fgetc(fp);
    readError = ferror(fp) != 0;
    closeOk = fclose(fp) == 0;
    if (!closeOk || readError || extraByte != EOF || bytesRead == 0) return false;
    stored[bytesRead] = '\0';

    if (strncmp(stored, "PBKDF2_SHA256$", 14) == 0) {
        if (bytesRead > 0 && stored[bytesRead - 1] == '\n') {
            stored[bytesRead - 1] = '\0';
        }
        unsigned int iterations = 0;
        char saltHex[ PASSWORD_SALT_BYTES * 2 + 1 ] = {0};
        char hashHex[ PASSWORD_HASH_BYTES * 2 + 1 ] = {0};
        int consumed = 0;
        unsigned char salt[PASSWORD_SALT_BYTES];
        unsigned char expected[PASSWORD_HASH_BYTES];
        unsigned char actual[PASSWORD_HASH_BYTES];
        bool valid;

        if (sscanf(stored, "PBKDF2_SHA256$%u$%32[0-9a-fA-F]$%64[0-9a-fA-F]%n",
                   &iterations, saltHex, hashHex, &consumed) != 3 ||
            stored[consumed] != '\0' ||
            strlen(saltHex) != sizeof(salt) * 2 ||
            strlen(hashHex) != sizeof(expected) * 2 ||
            iterations < 100000U || iterations > 1000000U ||
            !hexToBytes(saltHex, salt, sizeof(salt)) ||
            !hexToBytes(hashHex, expected, sizeof(expected))) {
            return false;
        }

        valid = derivePasswordHash(inputPassword, salt, iterations, actual) &&
                constantTimeEqual(expected, actual, sizeof(expected));
        memset(salt, 0, sizeof(salt));
        memset(expected, 0, sizeof(expected));
        memset(actual, 0, sizeof(actual));
        return valid;
    }

    /* Legacy files were NUL-terminated plaintext. Upgrade only after a match. */
    if (bytesRead >= 2 && stored[bytesRead - 1] == '\0' &&
        memchr(stored, '\0', bytesRead - 1) == NULL &&
        strcmp(inputPassword, stored) == 0) {
        return setAdminPassword(inputPassword);
    }
    return false;
}

/* Change password after verifying the current credential. */
bool changeAdminPassword(void) {
    char currentPass[64] = {0};
    char newPass[64] = {0};
    char confirmPass[64] = {0};
    bool ok = false;

    getPasswordInput("Enter current admin password: ", currentPass, sizeof(currentPass));
    if (!verifyAdminPassword(currentPass)) {
        printf("\n[-] Authentication failed! Current password incorrect.\n");
        goto cleanup;
    }

    getPasswordInput("Enter new admin password (min 12 characters): ", newPass, sizeof(newPass));
    if (strlen(newPass) < 12) {
        printf("\n[-] Password too short! Must be at least 12 characters.\n");
        goto cleanup;
    }

    getPasswordInput("Confirm new admin password: ", confirmPass, sizeof(confirmPass));
    if (strcmp(newPass, confirmPass) != 0) {
        printf("\n[-] Passwords do not match!\n");
        goto cleanup;
    }

    ok = setAdminPassword(newPass);
    if (ok) printf("\n[+] Admin password changed successfully!\n");
    else printf("\n[-] Password could not be saved securely.\n");

cleanup:
    memset(currentPass, 0, sizeof(currentPass));
    memset(newPass, 0, sizeof(newPass));
    memset(confirmPass, 0, sizeof(confirmPass));
    return ok;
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
            memset(password, 0, sizeof(password));
            printf("\nReturning to Main Menu...\n");
            return false;
        }

        if (verifyAdminPassword(password)) {
            memset(password, 0, sizeof(password));
            printf("\n[+] Access Granted! Welcome Admin.\n");
            return true;
        }

        memset(password, 0, sizeof(password));
        attempts--;
        if (attempts > 0) {
            printf("[-] Invalid password. Remaining attempts: %d\n", attempts);
        } else {
            printf("[-] Too many failed attempts. Returning to Main Menu.\n");
        }
    }

    return false;
}
