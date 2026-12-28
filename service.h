// SPDX-License-Identifier: MIT
#pragma once
#include <stddef.h>
int random_bytes(void *,size_t);
int transmit(const void *,size_t);
int receive(void *,size_t);
int deliver(const void *,size_t);
int secure_exchange(const char *,const void *,size_t);
