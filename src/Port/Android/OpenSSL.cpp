// the ports talk to no https server (the dead blammo server is answered in process), so tls never connects.
#include "openssl/ssl.h"

int SSL_library_init()
{
    return 1;
}

void SSL_load_error_strings()
{
}

void ERR_load_BIO_strings()
{
}

void OPENSSL_add_all_algorithms_noconf()
{
}

const SSL_METHOD* TLSv1_client_method()
{
    return nullptr;
}

SSL_CTX* SSL_CTX_new(const SSL_METHOD* method)
{
    return nullptr;
}

void SSL_CTX_free(SSL_CTX* ctx)
{
}

long SSL_ctrl(SSL* ssl, int cmd, long larg, void* parg)
{
    return 0;
}

unsigned long ERR_get_error()
{
    return 0;
}

char* ERR_error_string(unsigned long error, char* buf)
{
    static char s_text[] = "tls is not available on this port";
    return s_text;
}

void ERR_print_errors_fp(FILE* fp)
{
}

BIO* BIO_new_ssl_connect(SSL_CTX* ctx)
{
    return nullptr;
}

long BIO_ctrl(BIO* bio, int cmd, long larg, void* parg)
{
    return 0;
}

int BIO_read(BIO* bio, void* data, int size)
{
    return -1;
}

int BIO_write(BIO* bio, const void* data, int size)
{
    return -1;
}

int BIO_test_flags(const BIO* bio, int flags)
{
    return 0;
}

void BIO_ssl_shutdown(BIO* bio)
{
}

void BIO_free_all(BIO* bio)
{
}
