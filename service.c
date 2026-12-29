// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
// One peer, one request, one response. No filesystem, DNS or process API.
#include "service.h"
#include "edos_syscall.h"
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <errno.h>

extern intptr_t channel(uintptr_t,uintptr_t,size_t,unsigned);
static int transport, entropy, plain;
static int endpoint(const char *path) {
    return channel((uintptr_t)path,2,0,SYS_OPEN);
}
int random_bytes(void *p,size_t n) { return channel(entropy,(uintptr_t)p,n,SYS_READ)==(intptr_t)n; }
int transmit(const void *p,size_t n) { return channel(transport,(uintptr_t)p,n,SYS_WRITE); }
int receive(void *p,size_t n) { return channel(transport,(uintptr_t)p,n,SYS_READ); }
int deliver(const void *p,size_t n) {
    while (n) {
        intptr_t sent=channel(plain,(uintptr_t)p,n,SYS_WRITE);
        if (sent<=0 || (size_t)sent>n) return 0;
        p=(const uint8_t *)p+sent;
        n-=sent;
    }
    return 1;
}
int read_request(char *request,size_t capacity) {
    if ((transport=endpoint("/ipc/tcp"))<0 ||
        (entropy=endpoint("/ipc/random"))<0 ||
        (plain=channel(OS_AF_UNIX,OS_SOCK_STREAM,0,SYS_TLS_SOCKETPAIR))<0) return -1;
    size_t used=0;
    while (used<capacity) {
        intptr_t n=channel(plain,(uintptr_t)(request+used),capacity-used,SYS_READ);
        if (n<0) return -1;
        if (!n) return (int)used;
        used+=n;
    }
    return -1;
}
int _fltused;
static int error;
int *__errno_location(void) { return &error; }
int clock_gettime(clockid_t id,struct timespec *ts) {
    return channel(id,(uintptr_t)ts,0,SYS_TIME);
}
char *getenv(const char *name) { return NULL; }
int strerror_r(int e,char *s,size_t n) {
    if (n<4) return ERANGE;
    memcpy(s,"E00",4);
    s[1]+=(e/10)%10;
    s[2]+=e%10;
    return 0;
}
_Noreturn void abort(void) { channel(127,0,0,0); __builtin_unreachable(); }

#include <sys/time.h>
#include <sys/stat.h>
#include <stdio.h>
const char __utc[]="UTC";
int gettimeofday(struct timeval *v,void *zone) {
    struct timespec t;
    if (clock_gettime(CLOCK_REALTIME,&t)) return -1;
    v->tv_sec=t.tv_sec;
    v->tv_usec=t.tv_nsec/1000;
    return 0;
}
unsigned sleep(unsigned seconds) {
    struct timespec t={seconds,0};
    return channel((uintptr_t)&t,0,0,19)?seconds:0;
}
// No disk-backed configuration or stdio streams in the filter.
int stat(const char *path,struct stat *st) { errno=EACCES; return -1; }
char *strerror(int e) { static char text[8]; strerror_r(e,text,sizeof text); return text; }
int __lockfile(FILE *f) { return 0; }
void __unlockfile(FILE *f) {}
void __stdio_exit_needed(void) {}

// One bounded arena per request. Recycle similarly sized TLS allocations.
typedef struct Block { struct Block *next; size_t order; } Block;
static Block *bins[24];
static unsigned char *arena;
static size_t used;
#define CAPACITY (16u<<20)
void *malloc(size_t n) {
    if (n>CAPACITY-sizeof(Block)) return NULL;
    unsigned i=5;
    while ((1u<<i)<n+sizeof(Block)) ++i;
    if (i>=24) return NULL;
    Block *b=bins[i];
    if (b) bins[i]=b->next;
    else {
        if (used>CAPACITY-(1u<<i)) return NULL;
        if (!arena) arena=(void *)channel(CAPACITY,0,0,3);
        if (!arena) return NULL;
        b=(Block *)(arena+used);
        used+=1u<<i;
        b->order=i;
    }
    return b+1;
}
void free(void *p) {
    if (!p) return;
    Block *b=(Block *)p-1;
    b->next=bins[b->order];
    bins[b->order]=b;
}
void *calloc(size_t count,size_t width) {
    if (width && count>SIZE_MAX/width) return NULL;
    void *p=malloc(count*width);
    return p?memset(p,0,count*width):NULL;
}
void *realloc(void *p,size_t n) {
    if (!p) return malloc(n);
    size_t prior=(1u<<((Block *)p-1)->order)-sizeof(Block);
    if (n<=prior) return p;
    void *next=malloc(n);
    if (next) { memcpy(next,p,prior); free(p); }
    return next;
}

// roots.py emits only PEM certificates, with no comments or other PEM types.
// The channel serves one bounded snapshot. All storage dies with this request.
int load_roots(void *store,int (*accept)(void *,const unsigned char *,size_t)) {
    static const char begin[]="-----BEGIN CERTIFICATE-----";
    static const char end[]="-----END CERTIFICATE-----";
    static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int fd=endpoint("/ipc/ca");
    size_t limit=512*1024;
    char *p=malloc(limit+1);
    unsigned char *der=malloc(8192);
    if (fd<0 || !p || !der) return 0;
    intptr_t size=channel(fd,(uintptr_t)p,limit,SYS_READ);
    if (size<=0 || size>limit || memchr(p,0,size)) return 0;
    p[size]=0;
    int loaded=0;
    for (;;) {
        while (*p=='\r' || *p=='\n') p++;
        if (!*p) return loaded;
        if (strncmp(p,begin,sizeof begin-1)) return 0;
        p+=sizeof begin-1;
        size_t n=0;
        unsigned bits=0,value=0,pad=0;
        while (*p && *p!='-') {
            char c=*p++;
            if (c=='\r' || c=='\n') continue;
            if (c=='=') {
                if (++pad>2) return 0;
                continue;
            }
            const char *digit=strchr(alphabet,c);
            if (pad || !digit) return 0;
            value=(value<<6)|(unsigned)(digit-alphabet);
            bits+=6;
            if (bits>=8) {
                if (n==8192) return 0;
                bits-=8;
                der[n++]=(unsigned char)(value>>bits);
            }
        }
        if (!n || bits!=pad*2 || (value&((1u<<bits)-1)) ||
            strncmp(p,end,sizeof end-1)) return 0;
        p+=sizeof end-1;
        loaded+=accept(store,der,n);
    }
}
