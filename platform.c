// SPDX-License-Identifier: GPL-2.0-only
#include "clock.h"
#include "dev.h"
#include "thread.h"
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#undef _MSC_VER
#include <crypto/rand_pool.h>

// Kernel TLS must never consume environment overrides from a caller.
int OPENSSL_issetugid(void) { return 1; }

int ossl_pool_add_nonce_data(RAND_POOL *pool) {
    unsigned char nonce[32];
    int ok=DevRandom(nonce,sizeof nonce)==sizeof nonce &&
           ossl_rand_pool_add(pool,nonce,sizeof nonce,0);
    OPENSSL_cleanse(nonce,sizeof nonce);
    return ok;
}

// OpenSSL falls back to its overallocating allocator for larger alignments.
int posix_memalign(void **p,size_t alignment,size_t size) {
    if (alignment<sizeof(void *) || (alignment&(alignment-1))) return EINVAL;
    void *m=malloc(size);
    if (!m) return ENOMEM;
    if ((uintptr_t)m & (alignment-1)) {free(m);return ENOMEM;}
    *p=m;
    return 0;
}
unsigned sleep(unsigned seconds) {
    while (seconds--) {
        unsigned start=ClockUptimeMs();
        while (ClockUptimeMs()-start<1000) ThreadYield();
    }
    return 0;
}

size_t ossl_pool_acquire_entropy(RAND_POOL *pool) {
    size_t len=ossl_rand_pool_bytes_needed(pool,1);
    if (len) {
        unsigned char *buf=ossl_rand_pool_add_begin(pool,len);
        if (!buf) return 0;
        if (DevRandom(buf,len)!=(int)len) {
            OPENSSL_cleanse(buf,len);
            ossl_rand_pool_add_end(pool,0,0);
            return 0;
        }
        if (!ossl_rand_pool_add_end(pool,len,len*8)) return 0;
    }
    return ossl_rand_pool_entropy_available(pool);
}
