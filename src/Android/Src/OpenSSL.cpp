#include "openssl/ssl.h"

#include "Decomp.h"

int SSL_library_init()
{
    NotPorted(0, "SSL_library_init");
}

void SSL_load_error_strings()
{
    NotPorted(0, "SSL_load_error_strings");
}

void ERR_load_BIO_strings()
{
    NotPorted(0, "ERR_load_BIO_strings");
}

void OPENSSL_add_all_algorithms_noconf()
{
    NotPorted(0, "OPENSSL_add_all_algorithms_noconf");
}

const SSL_METHOD* TLSv1_client_method()
{
    NotPorted(0, "TLSv1_client_method");
}

SSL_CTX* SSL_CTX_new(const SSL_METHOD* method)
{
    NotPorted(0, "SSL_CTX_new");
}

void SSL_CTX_free(SSL_CTX* ctx)
{
    NotPorted(0, "SSL_CTX_free");
}

long SSL_ctrl(SSL* ssl, int cmd, long larg, void* parg)
{
    NotPorted(0, "SSL_ctrl");
}

unsigned long ERR_get_error()
{
    NotPorted(0, "ERR_get_error");
}

char* ERR_error_string(unsigned long error, char* buf)
{
    NotPorted(0, "ERR_error_string");
}

void ERR_print_errors_fp(FILE* fp)
{
    NotPorted(0, "ERR_print_errors_fp");
}

BIO* BIO_new_ssl_connect(SSL_CTX* ctx)
{
    NotPorted(0, "BIO_new_ssl_connect");
}

long BIO_ctrl(BIO* bio, int cmd, long larg, void* parg)
{
    NotPorted(0, "BIO_ctrl");
}

int BIO_read(BIO* bio, void* data, int size)
{
    NotPorted(0, "BIO_read");
}

int BIO_write(BIO* bio, const void* data, int size)
{
    NotPorted(0, "BIO_write");
}

int BIO_test_flags(const BIO* bio, int flags)
{
    NotPorted(0, "BIO_test_flags");
}

void BIO_ssl_shutdown(BIO* bio)
{
    NotPorted(0, "BIO_ssl_shutdown");
}

void BIO_free_all(BIO* bio)
{
    NotPorted(0, "BIO_free_all");
}
