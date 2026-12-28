#undef OPENSSL_SYS_UNIX
#define NO_SYSLOG
_Static_assert(sizeof(long long)==8,"EDOS requires 64 bit long long");
#include <string.h>
// OpenSSL selects the GNU return convention under _GNU_SOURCE.
static inline char *edos_error(int e, char *buf, size_t n) {
    return strerror_r(e,buf,n) ? NULL : buf;
}
#define strerror_r edos_error
