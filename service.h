// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
#include <stddef.h>
int read_request(char *,size_t);
int random_bytes(void *,size_t);
int transmit(const void *,size_t);
int receive(void *,size_t);
int deliver(const void *,size_t);
int secure_exchange(const char *,const void *,size_t);
int load_roots(void *,int (*)(void *,const unsigned char *,size_t));
