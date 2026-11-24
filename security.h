#ifndef SECURITY_H
#define SECURITY_H

#include <string>
using namespace std;

// MEMBER 2:
// Implement registration and login in security.cpp.
// Also implement password hashing, account validation,
// duplicate username checking, and security logging.

void registerAccount();

bool loginAccount(string& username, string& role);

#endif
