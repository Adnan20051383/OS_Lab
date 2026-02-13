// advanced_server.c

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define MAX_CLIENTS 100
#define MAX_PRODUCTS 200
#define BUFFER_SIZE 1024
#define NAME_LEN 64
#define PROD_NAME_LEN 64

struct product {
    char name[PROD_NAME_LEN];
    int count;
};

typedef struct {
    char name[NAME_LEN];             
    struct product prods[MAX_PRODUCTS];
    int prod_count;
    int socket_fd;
    int active;                     
    pthread_mutex_t lock;              
} client_t;

client_t clients[MAX_CLIENTS];
pthread_mutex_t clients_lock = PTHREAD_MUTEX_INITIALIZER;


int find_client_index_by_name(const char *name) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].active && strcmp(clients[i].name, name) == 0)
            return i;
    }
    return -1;
}

int create_client_record(const char *name, int sockfd) {
    pthread_mutex_lock(&clients_lock);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!clients[i].active) {
            clients[i].active = 1;
            strncpy(clients[i].name, name, NAME_LEN-1);
            clients[i].name[NAME_LEN-1] = '\0';
            clients[i].prod_count = 0;
            clients[i].socket_fd = sockfd;
            pthread_mutex_init(&clients[i].lock, NULL);
            pthread_mutex_unlock(&clients_lock);
            return i;
        }
    }
    pthread_mutex_unlock(&clients_lock);
    return -1;
}

void remove_client_record(int idx) {
    if (idx < 0 || idx >= MAX_CLIENTS) return;
    pthread_mutex_lock(&clients_lock);
    clients[idx].active = 0;
    close(clients[idx].socket_fd);
    pthread_mutex_destroy(&clients[idx].lock);
    clients[idx].prod_count = 0;
    clients[idx].name[0] = '\0';
    pthread_mutex_unlock(&clients_lock);
}

int prod_find(int client_idx, const char *pname) {
    for (int i = 0; i < clients[client_idx].prod_count; i++)
        if (strcmp(clients[client_idx].prods[i].name, pname) == 0)
            return i;
    return -1;
}

void send_reply(int sockfd, const char *msg) {
    send(sockfd, msg, strlen(msg), 0);
}

void handle_command_for_client(int client_idx, char *command) {
    char cmd[32], arg1[PROD_NAME_LEN], arg2[64], arg3[NAME_LEN];
    int num = sscanf(command, "%31s %63s %63s %63s", cmd, arg1, arg2, arg3);
    int sockfd = clients[client_idx].socket_fd;

    if (num <= 0) {
        send_reply(sockfd, "Empty command.\n");
        return;
    }

    if (strcmp(cmd, "list") == 0) {
        pthread_mutex_lock(&clients[client_idx].lock);
        if (clients[client_idx].prod_count == 0) {
            send_reply(sockfd, "Warehouse is empty.\n");
        } else {
            char buf[BUFFER_SIZE];
            buf[0] = '\0';
            for (int i = 0; i < clients[client_idx].prod_count; i++) {
                char line[128];
                snprintf(line, sizeof(line), "%s: %d\n",
                         clients[client_idx].prods[i].name,
                         clients[client_idx].prods[i].count);
                strncat(buf, line, sizeof(buf)-strlen(buf)-1);
            }
            send_reply(sockfd, buf);
        }
        pthread_mutex_unlock(&clients[client_idx].lock);

    } else if (strcmp(cmd, "create") == 0) {
        if (num < 2) {
            send_reply(sockfd, "Usage: create [name] [optional_initial_count]\n");
            return;
        }
        int initial = 0;
        if (num >= 3) initial = atoi(arg2);
        if (initial < 0) initial = 0;

        pthread_mutex_lock(&clients[client_idx].lock);
        if (clients[client_idx].prod_count >= MAX_PRODUCTS) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product list full.\n");
            return;
        }
        if (prod_find(client_idx, arg1) != -1) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product already exists.\n");
            return;
        }
        strncpy(clients[client_idx].prods[clients[client_idx].prod_count].name, arg1, PROD_NAME_LEN-1);
        clients[client_idx].prods[clients[client_idx].prod_count].count = initial;
        clients[client_idx].prod_count++;
        pthread_mutex_unlock(&clients[client_idx].lock);

        char out[128];
        snprintf(out, sizeof(out), "Product '%s' created with count %d\n", arg1, initial);
        send_reply(sockfd, out);

    } else if (strcmp(cmd, "add") == 0) {
        if (num != 3) { send_reply(sockfd, "Usage: add [name] [amount]\n"); return; }
        int amt = atoi(arg2);
        if (amt < 0) { send_reply(sockfd, "Error: invalid amount.\n"); return; }

        pthread_mutex_lock(&clients[client_idx].lock);
        int pidx = prod_find(client_idx, arg1);
        if (pidx == -1) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product not found.\n");
            return;
        }
        clients[client_idx].prods[pidx].count += amt;
        int newc = clients[client_idx].prods[pidx].count;
        pthread_mutex_unlock(&clients[client_idx].lock);

        char out[128];
        snprintf(out, sizeof(out), "Added %d to %s (new count = %d)\n", amt, arg1, newc);
        send_reply(sockfd, out);

    } else if (strcmp(cmd, "reduce") == 0) {
        if (num != 3) { send_reply(sockfd, "Usage: reduce [name] [amount]\n"); return; }
        int amt = atoi(arg2);
        if (amt < 0) { send_reply(sockfd, "Error: invalid amount.\n"); return; }

        pthread_mutex_lock(&clients[client_idx].lock);
        int pidx = prod_find(client_idx, arg1);
        if (pidx == -1) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product not found.\n");
            return;
        }
        if (clients[client_idx].prods[pidx].count - amt < 0) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: insufficient stock.\n");
            return;
        }
        clients[client_idx].prods[pidx].count -= amt;
        int newc = clients[client_idx].prods[pidx].count;
        pthread_mutex_unlock(&clients[client_idx].lock);

        char out[128];
        snprintf(out, sizeof(out), "Reduced %d from %s (new count = %d)\n", amt, arg1, newc);
        send_reply(sockfd, out);

    } else if (strcmp(cmd, "remove") == 0) {
        if (num != 2) { send_reply(sockfd, "Usage: remove [name]\n"); return; }

        pthread_mutex_lock(&clients[client_idx].lock);
        int pidx = prod_find(client_idx, arg1);
        if (pidx == -1) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product not found.\n");
            return;
        }
        if (clients[client_idx].prods[pidx].count != 0) {
            pthread_mutex_unlock(&clients[client_idx].lock);
            send_reply(sockfd, "Error: product count must be zero to remove.\n");
            return;
        }
        for (int i = pidx; i < clients[client_idx].prod_count - 1; i++)
            clients[client_idx].prods[i] = clients[client_idx].prods[i+1];
        clients[client_idx].prod_count--;
        pthread_mutex_unlock(&clients[client_idx].lock);

        char out[128];
        snprintf(out, sizeof(out), "Product '%s' removed.\n", arg1);
        send_reply(sockfd, out);

    } else if (strcmp(cmd, "transfer") == 0) {

        if (num != 4) { send_reply(sockfd, "Usage: transfer [product_name] [amount] [dest_name]\n"); return; }
        int amt = atoi(arg2);
        if (amt <= 0) { send_reply(sockfd, "Error: invalid amount.\n"); return; }


        pthread_mutex_lock(&clients_lock);
        int dest_idx = find_client_index_by_name(arg3);
        int src_idx = client_idx;
        if (dest_idx == -1) {
            pthread_mutex_unlock(&clients_lock);
            send_reply(sockfd, "Error: destination client not found.\n");
            return;
        }

        if (src_idx == dest_idx) {
            pthread_mutex_unlock(&clients_lock);
            send_reply(sockfd, "Error: cannot transfer to yourself.\n");
            return;
        }
        int first = src_idx < dest_idx ? src_idx : dest_idx;
        int second = src_idx < dest_idx ? dest_idx : src_idx;

        pthread_mutex_lock(&clients[first].lock);
        pthread_mutex_lock(&clients[second].lock);
        pthread_mutex_unlock(&clients_lock);


        int pidx = prod_find(src_idx, arg1);
        if (pidx == -1) {
            pthread_mutex_unlock(&clients[second].lock);
            pthread_mutex_unlock(&clients[first].lock);
            send_reply(sockfd, "Error: product not found in your warehouse.\n");
            return;
        }
        if (clients[src_idx].prods[pidx].count < amt) {
            pthread_mutex_unlock(&clients[second].lock);
            pthread_mutex_unlock(&clients[first].lock);
            send_reply(sockfd, "Error: insufficient stock to transfer.\n");
            return;
        }

        clients[src_idx].prods[pidx].count -= amt;

        int dpidx = prod_find(dest_idx, arg1);
        if (dpidx == -1) {
            if (clients[dest_idx].prod_count < MAX_PRODUCTS) {
                strncpy(clients[dest_idx].prods[clients[dest_idx].prod_count].name, arg1, PROD_NAME_LEN-1);
                clients[dest_idx].prods[clients[dest_idx].prod_count].count = amt;
                clients[dest_idx].prod_count++;
            } else {

                clients[src_idx].prods[pidx].count += amt;
                pthread_mutex_unlock(&clients[second].lock);
                pthread_mutex_unlock(&clients[first].lock);
                send_reply(sockfd, "Error: destination product list full.\n");
                return;
            }
        } else {
            clients[dest_idx].prods[dpidx].count += amt;
        }

        pthread_mutex_unlock(&clients[second].lock);
        pthread_mutex_unlock(&clients[first].lock);

        char out[256];
        snprintf(out, sizeof(out), "Transferred %d of '%s' to %s.\n", amt, arg1, clients[dest_idx].name);
        send_reply(sockfd, out);

    } else if (strcmp(cmd, "quit") == 0) {
        send_reply(sockfd, "Goodbye.\n");

        remove_client_record(client_idx);

    } else {
        send_reply(sockfd, "Unknown command.\n");
    }
}

void *client_thread(void *arg) {
    int idx = *((int*)arg);
    free(arg);

    int sockfd = clients[idx].socket_fd;
    char buffer[BUFFER_SIZE];

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        ssize_t r = recv(sockfd, buffer, sizeof(buffer)-1, 0);
        if (r <= 0) {
            remove_client_record(idx);
            pthread_exit(NULL);
        }
        buffer[r] = '\0';

        char *nl = strchr(buffer, '\n');
        if (nl) *nl = '\0';

        handle_command_for_client(idx, buffer);


        pthread_mutex_lock(&clients_lock);
        if (!clients[idx].active) {
            pthread_mutex_unlock(&clients_lock);
            pthread_exit(NULL);
        }
        pthread_mutex_unlock(&clients_lock);
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s [port]\n", argv[0]);
        exit(1);
    }

    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].active = 0;
    }

    int server_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); exit(1); }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(atoi(argv[1]));
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen");
        exit(1);
    }
    printf("Server running on port %s...\n", argv[1]);

    while (1) {
        addr_size = sizeof(client_addr);
        int client_sock = accept(server_fd, (struct sockaddr*)&client_addr, &addr_size);
        if (client_sock < 0) { perror("accept"); continue; }


        char namebuf[NAME_LEN];
        memset(namebuf, 0, sizeof(namebuf));
        ssize_t r = recv(client_sock, namebuf, sizeof(namebuf)-1, 0);
        if (r <= 0) { close(client_sock); continue; }
        namebuf[r] = '\0';

        char *nl = strchr(namebuf, '\n');
        if (nl) *nl = '\0';


        pthread_mutex_lock(&clients_lock);
        int exists = find_client_index_by_name(namebuf);
        if (exists != -1) {
            pthread_mutex_unlock(&clients_lock);
            char msg[128];
            snprintf(msg, sizeof(msg), "Error: client name '%s' already in use. Disconnecting.\n", namebuf);
            send(client_sock, msg, strlen(msg), 0);
            close(client_sock);
            continue;
        }
        pthread_mutex_unlock(&clients_lock);

        int *pidx = malloc(sizeof(int));
        int idx = create_client_record(namebuf, client_sock);
        if (idx == -1) {
            char *msg = "Server full. Try later.\n";
            send(client_sock, msg, strlen(msg), 0);
            close(client_sock);
            free(pidx);
            continue;
        }
        *pidx = idx;


        char wel[128];
        snprintf(wel, sizeof(wel), "Welcome %s! Available commands: list, create, add, reduce, remove, transfer, quit\n", namebuf);
        send(client_sock, wel, strlen(wel), 0);

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_thread, pidx) != 0) {
            perror("pthread_create");
            remove_client_record(idx);
            free(pidx);
            continue;
        }
        pthread_detach(tid);
        printf("Client '%s' connected (idx=%d).\n", namebuf, idx);
    }

    close(server_fd);
    return 0;
}

