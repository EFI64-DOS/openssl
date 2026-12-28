// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <time.h>
#define hidden
#define weak_alias(f,g) extern __typeof__(f) g __attribute__((alias(#f)))
#define __DEFINED_struct__IO_FILE
#define __clock_gettime clock_gettime
char *__stpcpy(char *,const char *);
char *__stpncpy(char *,const char *,size_t);
char *__strchrnul(const char *,int);
void *__memrchr(const void *,int,size_t);
struct tm *__gmtime_r(const time_t *,struct tm *);
void __qsort_r(void *,size_t,size_t,int (*)(const void *,const void *,void *),void *);
#define _INTERNAL_SYSCALL_H
