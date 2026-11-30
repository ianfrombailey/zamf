// the openssl calls bl_socket makes (the system libssl on android). the host port implements these.
#pragma once

#include <cstdio>

struct BIO;
struct SSL;
struct SSL_CTX;
struct SSL_METHOD;

#define BIO_C_SET_CONNECT 100
#define BIO_C_SET_NBIO 102
#define BIO_C_GET_FD 105
#define BIO_C_GET_SSL 110
#define BIO_FLAGS_SHOULD_RETRY 8
#define SSL_CTRL_MODE 33
#define SSL_MODE_AUTO_RETRY 4

int SSL_library_init();
void SSL_load_error_strings();
void ERR_load_BIO_strings();
void OPENSSL_add_all_algorithms_noconf();
const SSL_METHOD* TLSv1_client_method();
SSL_CTX* SSL_CTX_new(const SSL_METHOD* method);
void SSL_CTX_free(SSL_CTX* ctx);
long SSL_ctrl(SSL* ssl, int cmd, long larg, void* parg);
unsigned long ERR_get_error();
char* ERR_error_string(unsigned long error, char* buf);
void ERR_print_errors_fp(FILE* fp);
BIO* BIO_new_ssl_connect(SSL_CTX* ctx);
long BIO_ctrl(BIO* bio, int cmd, long larg, void* parg);
int BIO_read(BIO* bio, void* data, int size);
int BIO_write(BIO* bio, const void* data, int size);
int BIO_test_flags(const BIO* bio, int flags);
void BIO_ssl_shutdown(BIO* bio);
void BIO_free_all(BIO* bio);
