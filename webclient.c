//
// Created by yengilmas on 21/05/26.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <openssl/ssl.h>
#include <openssl/err.h>

int main() {
    const char *hostname = "api.smartlogo.uz";
    const char *port = "443";

    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    printf("[*] %s uchun IP manzil qidirilmoqda ....\n", hostname);
    int status = getaddrinfo(hostname, port, &hints, &server_info);

    if (status != 0) {
        fprintf(stderr, "getaddrinfo xatosi: %s\n", gai_strerror(status));
        return 1;
    }

    struct sockaddr_in *ipv4 = (struct sockaddr_in *) server_info->ai_addr;
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &(ipv4->sin_addr), ip_str,INET_ADDRSTRLEN);
    printf("[*] %s ning IP manzili: %s\n", hostname, ip_str);


    int sockfd = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);


    struct timeval tv;

    tv.tv_sec = 5;
    tv.tv_usec = 0;

    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (const char *) &tv, sizeof(tv)) < 0) {
        perror("Timeout o'rnatishda xatolik");
    }

    if (sockfd == -1) {
        perror("socket xatosi");
        freeaddrinfo(server_info);
        return 1;
    }

    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();


    const SSL_METHOD *method = TLS_client_method();
    SSL_CTX *ctx = SSL_CTX_new(method);

    if (ctx == NULL) {
        ERR_print_errors_fp(stderr);
        return 1;
    }

    printf("[*] %s:%s ga ulanish ....\n", ip_str, port);
    if (connect(sockfd, server_info->ai_addr, server_info->ai_addrlen) == -1) {
        perror("connect xatosi");
        close(sockfd);
        freeaddrinfo(server_info);
        return 1;
    }

    printf("[+] Ulanish muvaffaqiyatli!\n");

    SSL *ssl = SSL_new(ctx);
    SSL_set_fd(ssl, sockfd);
    SSL_set_tlsext_host_name(ssl, hostname);
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    SSL_set1_host(ssl, hostname);

    if (!SSL_CTX_set_default_verify_paths(ctx)) {
        fprintf(stderr, "[!] Standart sertifikatlar ro'yxatini yuklab bo'lmadi.\n");
    }

    if (SSL_connect(ssl) <= 0) {
        ERR_print_errors_fp(stderr);
        SSL_free(ssl);
        close(sockfd);
        SSL_CTX_free(ctx);
        return 1;
    }

    long verify_result = SSL_get_verify_result(ssl);
    if (verify_result != X509_V_OK) {
        fprintf(stderr, "[!] XAVF: Sertifikatni tasdiqlab bo'lmadi! Xato kodi: %ld\n", verify_result);
    } else {
        printf("[+] SSL Sertifikat muvaffaqiyatli tasdiqlandi!\n");
    }
    printf("[+] SSL Handshake muvaffaqiyatli yakunlandi!\n");

    freeaddrinfo(server_info);


    char request[1024];
    const char *json_body = "{\"phoneNumber\": \"+998880305097\",\"password\": \"A12D34M56M11N\"}";
    int body_length = strlen(json_body);
    const char *token =
            "eyJhbGciOiJIUzUxMiJ9.eyJzdWIiOiJmODc2MjExNC1hNGJjLTQ2OGUtYjJiZS02ZDAzZTM1YTA3OWMiLCJyb2xlcyI6WyJST0xFX0FETUlOIl0sInBob25lIjoiKzk5ODg4MDMwNTA5NyIsImlhdCI6MTc4MDM0MzUwMCwiZXhwIjoxNzgwNDMzNTAwfQ.yUXQnAWZiJHBijujchMXr2HQm-PEIgm9WbWL1NesFrzfo9RUa8Z02GC5ECYyqh23h1nXi5Mgf_qKIESOtgBO9g";
    snprintf(request, sizeof(request),
             "GET /api/v1/profile/me HTTP/1.1\r\n"
             "Host: %s\r\n"
             "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64)\r\n" // <--- Server bizni brauzer deb o'ylashi uchun
             "Authorization: Bearer %s\r\n"
             "Accept: */*\r\n"
             "Content-Type: application/json\r\n"
             "Connection: close\r\n\r\n",
             hostname, token);

    if (SSL_write(ssl, request, strlen(request)) <= 0) {
        perror("SSL_write xatosi");
        close(sockfd);
        return 1;
    }

    int buffer_length = 500;
    char *buffer = malloc(buffer_length);

    int total_bytes = 0;
    int num_bytes = 0;

    int status_code = 0;

    while ((num_bytes = SSL_read(ssl, buffer + total_bytes, buffer_length - total_bytes - 1)) > 0) {
        total_bytes += num_bytes;
        if (total_bytes >= buffer_length - 100) {
            int new_length = buffer_length * 2;
            char *temp = realloc(buffer, new_length);
            if (temp == NULL) {
                perror("Xotirani kattalashtirishda xatolik!");
                free(buffer); // Eski xotirani tozalab, dasturni to'xtatamiz
                return 1;
            }
            buffer = temp;
            buffer_length = new_length;
        }
    }

    if (sscanf(buffer, "HTTP/1.%*d %d", &status_code) == 1) {
        printf("[DEBUG] HTTP Status Kodi: %d\n", status_code);

        if (status_code == 200) {
            printf("[+] Avtorizatsiya muvaffaqiyatli!\n");
        } else if (status_code == 401) {
            printf("[!] Xatolik: Token yaroqsiz yoki eskirgan!\n");
        } else if (status_code == 404) {
            printf("[!] Xatolik: Bunday manzil topilmadi!\n");
        }
    }

    if (num_bytes == -1) {
        perror("\n[!] Ma'lumot qabul qilishda xatolik");
        free(buffer);
        close(sockfd);
        return 1;
    }

    buffer[total_bytes] = '\0';
    printf("[DEBUG] Serverdan qabul qilingan jami baytlar: %d\n", total_bytes);
    printf("[+] HTTP So'rov yuborildi . Javob kutilmoqda  ....\n\n");
    printf("================SERVER JAVOBI================\n");

    for (int i = 0; i < total_bytes; i++) {
        unsigned char c = buffer[i];
        if (c >= 32 && c <= 126) {
            putchar(c);
        } else if (c == '\n') {
            putchar('\n');
        } else if (c == '\r') {
            continue;;
        } else {
            printf("\\x%02x", c);
        }
    }

    char *json_start = strstr(buffer, "\r\n\r\n");
    printf("================SERVER JAVOBI (FAQAT JSON)================\n");

    if (json_start != NULL) {
        json_start += 4;

        while (*json_start != '\0') {
            if (*json_start != '\r') {
                putchar(*json_start);
            }
            json_start++;
        }
        printf("\n");
    } else {
        printf("[!] HTTP sarlavhalari ajratuvchisi topilmadi. To'liq javob:\n%s\n", buffer);
    }

    SSL_free(ssl);
    close(sockfd);
    SSL_CTX_free(ctx);
    free(buffer);
    printf("[*] Aloqa yopildi . Dastur tugadi .\n");
    return 0;
}
