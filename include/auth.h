#ifndef AUTH_H
#define AUTH_H

#include "common.h"

/* Admin authentication functions */
void initAdminPassword(void);
bool verifyAdminPassword(const char *inputPassword);
bool changeAdminPassword(void);
bool promptAdminLogin(void);

#endif /* AUTH_H */
