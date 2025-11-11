#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

#define BACKLOG 5
#define BUF_SIZE 8192

static void init_openssl() {
    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();
}
static void cleanup_openssl() {
    ERR_free_strings();
    EVP_cleanup();
}

SSL_CTX *create_server_ctx() {
    const SSL_METHOD *method = TLS_server_method();
    SSL_CTX *ctx = SSL_CTX_new(method);
    if (!ctx) {
        fprintf(stderr, "Unable to create SSL context\n");
        ERR_print_errors_fp(stderr);
        return NULL;
    }
    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    SSL_CTX_set_max_proto_version(ctx, TLS1_2_VERSION);
    return ctx;
}

int create_listen_socket(int port) {
    int sock;
    struct sockaddr_in addr;
    int opt = 1;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return -1; }

    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(sock);
        return -1;
    }
    if (listen(sock, BACKLOG) < 0) {
        perror("listen");
        close(sock);
        return -1;
    }
    return sock;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return 1;
    }
    int port = atoi(argv[1]);

    init_openssl();
    SSL_CTX *ctx = create_server_ctx();
    if (!ctx) return 1;

    if (SSL_CTX_use_certificate_file(ctx, "certs/server.crt", SSL_FILETYPE_PEM) <= 0 ||
        SSL_CTX_use_PrivateKey_file(ctx, "certs/server.key", SSL_FILETYPE_PEM) <= 0) {
        fprintf(stderr, "Error loading server certificate or key\n");
        ERR_print_errors_fp(stderr);
        return 1;
    }
    if (!SSL_CTX_load_verify_locations(ctx, "certs/ca.crt", NULL)) {
        fprintf(stderr, "Error loading CA file\n");
        ERR_print_errors_fp(stderr);
        return 1;
    }

    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER | SSL_VERIFY_FAIL_IF_NO_PEER_CERT, NULL);

    int listen_sock = create_listen_socket(port);
    if (listen_sock < 0) return 1;

    printf("Server listening on port %d\n", port);

    while (1) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        int client_sock = accept(listen_sock, (struct sockaddr*)&client_addr, &len);
        if (client_sock < 0) continue;

        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
        printf("Connection from %s:%d\n", client_ip, ntohs(client_addr.sin_port));

        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, client_sock);

        if (SSL_accept(ssl) <= 0) {
            fprintf(stderr, "TLS handshake failed: ");
            ERR_print_errors_fp(stderr);
            SSL_free(ssl);
            close(client_sock);
            continue;
        }

        X509 *peer = SSL_get_peer_certificate(ssl);
        long verify_res = SSL_get_verify_result(ssl);
        if (!peer || verify_res != X509_V_OK) {
            const char *msg = "peer did not return a certificate or returned an invalid one\n";
            fprintf(stderr, "%s", msg);
            SSL_write(ssl, msg, strlen(msg));
            if (peer) X509_free(peer);
            SSL_free(ssl);
            close(client_sock);
            continue;
        }
        if (peer) X509_free(peer);

        char buf[BUF_SIZE + 1] = {0};
        int r = SSL_read(ssl, buf, BUF_SIZE);
        if (r > 0) {
            buf[r] = '\0';
            printf("Received:\n%s\n", buf);
            if (strstr(buf, "<UserName>Sousi</UserName>") && strstr(buf, "<Password>123</Password>")) {
                const char *resp =
                    "<Body>\n"
                    "  <Name>sousi.com</Name>\n"
                    "  <year>1.5</year>\n"
                    "  <BlogType>Embedede and c c++</BlogType>\n"
                    "  <Author>John Johny</Author>\n"
                    "</Body>\n";
                SSL_write(ssl, resp, strlen(resp));
            } else {
                const char *inv = "Invalid Message\n";
                SSL_write(ssl, inv, strlen(inv));
            }
        }

        SSL_shutdown(ssl);
        SSL_free(ssl);
        close(client_sock);
    }

    SSL_CTX_free(ctx);
    cleanup_openssl();
    return 0;
}
