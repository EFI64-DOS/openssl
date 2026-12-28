// SPDX-License-Identifier: MIT
// One peer, one request, one response. No filesystem, DNS or process API.
#include "service.h"
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <errno.h>

extern intptr_t channel(uintptr_t,uintptr_t,size_t,unsigned);
enum { OPEN=8, READ=9, WRITE=10, TIME=17 };
static int transport, entropy, plain;
static int endpoint(const char *path) {
    return channel((uintptr_t)path,2,0,OPEN);
}
int random_bytes(void *p,size_t n) { return channel(entropy,(uintptr_t)p,n,READ)==(intptr_t)n; }
int transmit(const void *p,size_t n) { return channel(transport,(uintptr_t)p,n,WRITE); }
int receive(void *p,size_t n) { return channel(transport,(uintptr_t)p,n,READ); }
int deliver(const void *p,size_t n) { return channel(plain,(uintptr_t)p,n,WRITE)==(intptr_t)n; }
int filter(int argc,char **argv) {
    char request[2048];
    if (argc!=2 || (transport=endpoint("/ipc/tcp"))<0 ||
        (entropy=endpoint("/ipc/random"))<0 || (plain=endpoint("/ipc/data"))<0) return 1;
    int n=channel(plain,(uintptr_t)request,sizeof request,READ);
    if (n<=0 || n==sizeof request) return 2;
    return secure_exchange(argv[1],request,n);
}
int _fltused;
static int error;
int *__errno_location(void) { return &error; }
int clock_gettime(clockid_t id,struct timespec *ts) {
    return channel(id,(uintptr_t)ts,0,TIME);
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
