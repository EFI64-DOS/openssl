// SPDX-License-Identifier: MIT
#include "service.h"
#include "trust.h"
#include <time.h>
#include <mbedtls/ssl.h>
#include <mbedtls/ctr_drbg.h>
mbedtls_ms_time_t mbedtls_ms_time(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC,&t)) return 0;
    return t.tv_sec*1000+t.tv_nsec/1000000;
}
static int seed(void *ctx,unsigned char *p,size_t n) { return random_bytes(p,n)?0:-1; }
static int send_data(void *ctx,const unsigned char *p,size_t n) { return transmit(p,n); }
static int recv_data(void *ctx,unsigned char *p,size_t n) { return receive(p,n); }
int secure_exchange(const char *host,const void *request,size_t length) {
    mbedtls_x509_crt ca;
    mbedtls_ssl_context s;
    mbedtls_ssl_config cfg;
    mbedtls_ctr_drbg_context rng;
    mbedtls_ctr_drbg_init(&rng);
    mbedtls_x509_crt_init(&ca);
    mbedtls_ssl_init(&s);
    mbedtls_ssl_config_init(&cfg);
    // Skip roots using algorithms unavailable in the small TLS profile.
    const unsigned char *der=trust_der;
    unsigned loaded=0;
    for (unsigned i=0;i<TRUST_COUNT;i++) {
        if (!mbedtls_x509_crt_parse_der(&ca,der,trust_lengths[i])) loaded++;
        der+=trust_lengths[i];
    }
    if (!loaded || mbedtls_ctr_drbg_seed(&rng,seed,NULL,NULL,0) ||
        mbedtls_ssl_config_defaults(&cfg,MBEDTLS_SSL_IS_CLIENT,MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT)) return 3;
    mbedtls_ssl_conf_ca_chain(&cfg,&ca,NULL);
    mbedtls_ssl_conf_authmode(&cfg,MBEDTLS_SSL_VERIFY_REQUIRED);
    mbedtls_ssl_conf_rng(&cfg,mbedtls_ctr_drbg_random,&rng);
    if (mbedtls_ssl_setup(&s,&cfg) || mbedtls_ssl_set_hostname(&s,host)) return 4;
    mbedtls_ssl_set_bio(&s,NULL,send_data,recv_data,NULL);
    if (mbedtls_ssl_handshake(&s) || mbedtls_ssl_get_verify_result(&s)) return 9;
    if (mbedtls_ssl_write(&s,request,length)!=(int)length) return 10;
    for (;;) {
        unsigned char block[16384];
        int n=mbedtls_ssl_read(&s,block,sizeof block);
        if (n==MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) return 0;
        if (n<=0 || !deliver(block,n)) return 11;
    }
}
