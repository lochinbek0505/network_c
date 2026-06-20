//
// Created by yengilmas on 22/05/26.
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define BACKLOG 10


int main() {
    int server_fd, client_socket;

    struct sockaddr_in address;

    int opt = 1;

    int addrlen = sizeof(address);

    char buffer[4096] = {0};

    if ((server_fd = socket(AF_INET,SOCK_STREAM, 0)) == 0) {
        perror("Socket yaratishda xatolik");
        exit(EXIT_FAILURE);
    }

    if (setsockopt(server_fd, SOL_SOCKET,SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt xatosi");
        exit(EXIT_FAILURE);
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *) &address, sizeof(address)) < 0) {
        perror("Bind xatosi");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd,BACKLOG) < 0) {
        perror("Listen xatosi");
        exit(EXIT_FAILURE);
    }

    printf("SERVER %d portida ishga tushdi...\n", PORT);

    while (1) {
        client_socket = accept(server_fd, (struct sockaddr *) &address, (socklen_t *) &addrlen);

        if (client_socket < 0) {
            perror("Accept xatosi");
            continue;
        }
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &address.sin_addr, client_ip, INET_ADDRSTRLEN);
        printf("Ushbu IP dan ulanish keldi: %s\n", client_ip);
        memset(buffer, 0, sizeof(buffer));
        ssize_t bytes_read = read(client_socket, buffer, sizeof(buffer));
        if (bytes_read > 0) {
            buffer[bytes_read] = '\0';
            printf("Qabul qilingan so'rov:\n%s\n", buffer);
            fflush(stdout);
        }

        const char *response =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/html; charset=UTF-8\r\n"
                "Connection: close\r\n"
                "\r\n"
                "<html><body><h1>Salom, dunyo!</h1><p>Bu oddiy HTTP server.</p></body></html>";
        write(client_socket,response,strlen(response));

        close(client_socket);
    }
}
