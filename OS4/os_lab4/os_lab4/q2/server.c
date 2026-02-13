// server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define MAX_PRODUCTS 100
#define BUFFER_SIZE 1024

struct product {
    char name[50];
    int count;
};

struct product warehouse[MAX_PRODUCTS];
int product_count = 0;

int find_product(const char* name) {
    for (int i = 0; i < product_count; i++) {
        if (strcmp(warehouse[i].name, name) == 0)
            return i;
    }
    return -1;
}

void handle_command(int client_socket, char* command) {
    char response[BUFFER_SIZE] = {0};
    char cmd[20], arg1[50], arg2[50];
    int n = sscanf(command, "%s %s %s", cmd, arg1, arg2);

    if (strcmp(cmd, "list") == 0) {
        if (product_count == 0) {
            strcpy(response, "Warehouse is empty.\n");
        } else {
            for (int i = 0; i < product_count; i++) {
                char line[100];
                sprintf(line, "%s: %d\n", warehouse[i].name, warehouse[i].count);
                strcat(response, line);
            }
        }

    } else if (strcmp(cmd, "create") == 0) {
        if (n < 2) {
            strcpy(response, "Usage: create [name] [optional_initial_count]\n");
        } else {
            if (find_product(arg1) != -1) {
                strcpy(response, "Error: product already exists.\n");
            } else {
                int count = (n == 3) ? atoi(arg2) : 0;
                if (count < 0) count = 0;
                strcpy(warehouse[product_count].name, arg1);
                warehouse[product_count].count = count;
                product_count++;
                sprintf(response, "Product '%s' created with count %d\n", arg1, count);
            }
        }

    } else if (strcmp(cmd, "add") == 0) {
        if (n != 3) {
            strcpy(response, "Usage: add [name] [amount]\n");
        } else {
            int idx = find_product(arg1);
            if (idx == -1) strcpy(response, "Error: product not found.\n");
            else {
                int amt = atoi(arg2);
                if (amt < 0) strcpy(response, "Error: invalid amount.\n");
                else {
                    warehouse[idx].count += amt;
                    sprintf(response, "Added %d to %s (new count = %d)\n",
                            amt, arg1, warehouse[idx].count);
                }
            }
        }

    } else if (strcmp(cmd, "reduce") == 0) {
        if (n != 3) {
            strcpy(response, "Usage: reduce [name] [amount]\n");
        } else {
            int idx = find_product(arg1);
            if (idx == -1) strcpy(response, "Error: product not found.\n");
            else {
                int amt = atoi(arg2);
                if (amt < 0 || warehouse[idx].count - amt < 0)
                    strcpy(response, "Error: insufficient stock or invalid amount.\n");
                else {
                    warehouse[idx].count -= amt;
                    sprintf(response, "Reduced %d from %s (new count = %d)\n",
                            amt, arg1, warehouse[idx].count);
                }
            }
        }

    } else if (strcmp(cmd, "remove") == 0) {
        if (n != 2) {
            strcpy(response, "Usage: remove [name]\n");
        } else {
            int idx = find_product(arg1);
            if (idx == -1) strcpy(response, "Error: product not found.\n");
            else if (warehouse[idx].count != 0)
                strcpy(response, "Error: product count must be zero to remove.\n");
            else {
                for (int i = idx; i < product_count - 1; i++)
                    warehouse[i] = warehouse[i + 1];
                product_count--;
                sprintf(response, "Product '%s' removed.\n", arg1);
            }
        }

    } else if (strcmp(cmd, "quit") == 0) {
        strcpy(response, "Goodbye.\n");
        send(client_socket, response, strlen(response), 0);
        close(client_socket);
        exit(0);

    } else {
        strcpy(response, "Unknown command.\n");
    }

    send(client_socket, response, strlen(response), 0);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s [port]\n", argv[0]);
        exit(1);
    }

    int server_fd, client_socket;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;
    char buffer[BUFFER_SIZE];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(argv[1]));
    server_addr.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_fd, 1);
    printf("Server running on port %s...\n", argv[1]);

    addr_size = sizeof(client_addr);
    client_socket = accept(server_fd, (struct sockaddr*)&client_addr, &addr_size);
    printf("Client connected.\n");

    while (1) {
        memset(buffer, 0, BUFFER_SIZE);
        recv(client_socket, buffer, BUFFER_SIZE, 0);
        if (strlen(buffer) > 0)
            handle_command(client_socket, buffer);
    }

    return 0;
}

