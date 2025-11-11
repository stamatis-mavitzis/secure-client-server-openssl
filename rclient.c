// Simplified rogue client using certs/ path (as before)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

int main(int argc, char **argv) {
    if (argc != 3) { fprintf(stderr, "Usage: %s <server-ip> <port>\n", argv[0]); return 1; }
    SSL_library_init(); SSL_load_error_strings(); OpenSSL_add_all_algorithms();
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    SSL_CTX_use_certificate_file(ctx, "certs/rclient.crt", SSL_FILETYPE_PEM);
    SSL_CTX_use_PrivateKey_file(ctx, "certs/rclient.key", SSL_FILETYPE_PEM);
    SSL_CTX_load_verify_locations(ctx, "certs/ca.crt", NULL);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr = { .sin_family = AF_INET, .sin_port = htons(atoi(argv[2])) };
    inet_pton(AF_INET, argv[1], &addr.sin_addr);
    connect(sock, (struct sockaddr*)&addr, sizeof(addr));
    SSL *ssl = SSL_new(ctx); SSL_set_fd(ssl, sock);
    if (SSL_connect(ssl) <= 0) ERR_print_errors_fp(stderr);
    SSL_free(ssl); close(sock); SSL_CTX_free(ctx);
    return 0;
}
