#ifndef AUTH_H
#define AUTH_H

#include "common.h"

 
bool initAdminPassword(void);
bool setupAdminPassword(void);
bool setAdminPassword(const char *password);
bool verifyAdminPassword(const char *inputPassword);
bool changeAdminPassword(void);
bool promptAdminLogin(void);

#endif  
