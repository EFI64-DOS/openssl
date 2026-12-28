#undef OPENSSL_SYS_UNIX
#define NO_SYSLOG
_Static_assert(sizeof(long long)==8,"EDOS requires 64 bit long long");
