// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "service.h"
#include <openssl/crypto.h>
#include <crypto/rand_pool.h>
int OPENSSL_issetugid(void) { return 1; }
// Keep the entropy transfer bounded and separate from the pool storage.
static int mix(RAND_POOL *pool,size_t count,int credited) {
    unsigned char sample[128];
    if (count>sizeof sample) return 0;
    int accepted=random_bytes(sample,count);
    if (accepted) accepted=ossl_rand_pool_add(pool,sample,count,credited ? 8*count:0);
    OPENSSL_cleanse(sample,sizeof sample);
    return accepted;
}
size_t ossl_pool_acquire_entropy(RAND_POOL *pool) {
    size_t wanted=ossl_rand_pool_bytes_needed(pool,1);
    if (wanted && !mix(pool,wanted,1)) return 0;
    return ossl_rand_pool_entropy_available(pool);
}
int ossl_pool_add_nonce_data(RAND_POOL *pool) { return mix(pool,32,0); }
