// advanced_client.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024
#define NAME_LEN 64

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Usage: %s [server-host] [port] [client-name]\n", argv[0]);
        exit(1);
    }

    char *server_host = argv[1];
    int port = atoi(argv[2]);
    char *client_name = argv[3];

    int sockfd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); exit(1); }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = inet_addr(server_host);

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        exit(1);
    }


    char namebuf[NAME_LEN];
    snprintf(namebuf, sizeof(namebuf), "%s\n", client_name);
    send(sockfd, namebuf, strlen(namebuf), 0);


    memset(buffer, 0, sizeof(buffer));
    ssize_t r = recv(sockfd, buffer, sizeof(buffer)-1, 0);
    if (r <= 0) { printf("Server closed connection.\n"); close(sockfd); exit(1); }
    buffer[r] = '\0';
    printf("%s", buffer);
    if (strncmp(buffer, "Error:", 6) == 0) { close(sockfd); exit(1); }


    while (1) {
        printf("> ");
        if (!fgets(buffer, sizeof(buffer), stdin)) break;

        buffer[strcspn(buffer, "\n")] = '\0';

        if (strlen(buffer) == 0) continue;
        send(sockfd, buffer, strlen(buffer), 0);

        memset(buffer, 0, sizeof(buffer));
        r = recv(sockfd, buffer, sizeof(buffer)-1, 0);
        if (r <= 0) {
            printf("Disconnected from server.\n");
            break;
        }
        buffer[r] = '\0';
        printf("%s", buffer);
        if (strstr(buffer, "Goodbye.") != NULL) break;
    }

    close(sockfd);
    return 0;
}

