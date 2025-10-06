#ifndef UTILS_H
#define UTILS_H
#include <string.h>
#include <ctype.h>
void clearScreen();
void trim_inplace(char* s);
typedef enum UnallocReason UnallocReason;
const char* reason_str(UnallocReason reason);
#endif