// SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
#include "service.h"
#include <openssl/ssl.h>

static int pull(BIO *b,char *p,int n) { return n>0 ? receive(p,n):0; }
static int push(BIO *b,const char *p,int n) { return n>0 ? transmit(p,n):0; }
static long control(BIO *b,int op,long arg,void *p) { return op==BIO_CTRL_FLUSH; }
static int anchor(void *store,const unsigned char *data,size_t n) {
    X509 *x=d2i_X509(NULL,&data,n);
    if (!x) return 0;
    int ok=X509_STORE_add_cert(store,x);
    X509_free(x);
    return ok;
}
// Process exit releases the session and its private arena on every path.
int secure_exchange(const char *name,const void *request,size_t length) {
    if (!OPENSSL_init_ssl(OPENSSL_INIT_NO_LOAD_CONFIG|OPENSSL_INIT_NO_ATEXIT,NULL)) return 3;
    SSL_CTX *ctx=SSL_CTX_new(TLS_client_method());
    if (!ctx || !SSL_CTX_set_min_proto_version(ctx,TLS1_2_VERSION)) return 4;
    X509_STORE *ca=SSL_CTX_get_cert_store(ctx);
    if (!load_roots(ca,anchor)) return 5;
    SSL_CTX_set_verify(ctx,SSL_VERIFY_PEER,NULL);
    SSL *session=SSL_new(ctx);
    if (!session || !SSL_set1_dnsname(session,name) || !SSL_set_tlsext_host_name(session,name)) return 6;
    BIO_METHOD *m=BIO_meth_new(BIO_TYPE_SOURCE_SINK|BIO_get_new_index(),"stream");
    if (!m || !BIO_meth_set_read(m,pull) || !BIO_meth_set_write(m,push) ||
        !BIO_meth_set_ctrl(m,control)) return 7;
    BIO *b=BIO_new(m);
    if (!b) return 8;
    BIO_set_init(b,1);
    SSL_set_bio(session,b,b);
    if (SSL_connect(session)!=1 || SSL_get_verify_result(session)!=X509_V_OK) return 9;
    if (SSL_write(session,request,length)!=(int)length) return 10;
    for (;;) {
        unsigned char block[16384];
        int n=SSL_read(session,block,sizeof block);
        if (n<=0) return SSL_get_error(session,n)==SSL_ERROR_ZERO_RETURN ? 0:11;
        if (!deliver(block,n)) return 12;
    }
}
