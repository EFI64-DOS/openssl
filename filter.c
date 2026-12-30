// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "service.h"
#include "edos_syscall.h"

int filter(int argc,char **argv) {
    static char request[OS_TLS_MAX_REQUEST+1];
    if (argc!=2) return 1;
    int n=read_request(request,sizeof request);
    if (n<=0 || n==sizeof request) return 2;
    return secure_exchange(argv[1],request,n);
}
