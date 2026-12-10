#include <string.h>

// Emitted by GCC when optimizing, e.g. for snprintf(dst, size, "%s", src). Written in terms of
// strlen and memcpy so that the compiler cannot turn the body back into a strcpy call.
char *strcpy(char *dst, const char *src) {
    memcpy(dst, src, strlen(src) + 1);
    return dst;
}
