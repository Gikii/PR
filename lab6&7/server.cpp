#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT "2137"
#define BACKLOG 10
#define MAX_USERS 10
#define MAX_MESSAGES 1000

typedef struct {
    char login[32];
    char password[32];
} User;

User users[MAX_USERS];
int user_count = 0;

typedef struct {
    char login[32];
    int sockfd;
} ActiveUser;

ActiveUser activeUsers[MAX_USERS];
int activeUsers_count = 0;

typedef struct {
    char from[32];
    char to[32];
    char text[512];
} Message;

Message messages[MAX_MESSAGES];
int message_count = 0;

void store_message(const char *from, const char *to, const char *text) {
    if (message_count < MAX_MESSAGES) {
        strcpy(messages[message_count].from, from);
        strcpy(messages[message_count].to, to);
        strcpy(messages[message_count].text, text);
        message_count++;
    }
}

int register_user(const char *login, const char *password) {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].login, login) == 0) {
            return 0; 
        }
    }

    if (user_count >= MAX_USERS) {
        return 0;
    }

    strcpy(users[user_count].login, login);
    strcpy(users[user_count].password, password);
    user_count++;

    return 1;
}

int login_user(const char *login, const char *password) {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].login, login) == 0 && strcmp(users[i].password, password) == 0) {
            return 1;
        }
    }
    return 0;
}
int find_socket_by_login(const char *login) {
    for (int i = 0; i < activeUsers_count; ++i) {
        if (strcmp(activeUsers[i].login, login) == 0) {
            return activeUsers[i].sockfd;
        }
    }
    return -1; // jeśli nie znaleziono
}

int find_login(const char* login){
    for(int i=0; i<user_count;++i){
        if (strcmp(users[i].login, login) == 0){
            return 1;
        }
    }
    return 0;
}

void add_client(const char *login, int sockfd) {
    for (int i = 0; i < activeUsers_count; ++i) {
        if (strcmp(activeUsers[i].login, login) == 0) {
            activeUsers[i].sockfd = sockfd; // zaktualizuj socket jeśli istnieje
            return;
        }
    }
    if (activeUsers_count < MAX_USERS) {
        strncpy(activeUsers[activeUsers_count].login, login, sizeof(activeUsers[activeUsers_count].login));
        activeUsers[activeUsers_count].sockfd = sockfd;
        activeUsers_count++;
    }
}

void remove_client_by_sockfd(int sockfd) {
    for (int i = 0; i < activeUsers_count; ++i) {
        if (activeUsers[i].sockfd == sockfd) {
            activeUsers[i] = activeUsers[activeUsers_count - 1]; // zamień z ostatnim
            activeUsers_count--;
            return;
        }
    }
}
void send_or_store_message(const char *from, const char *to, const char *text) {
    int to_sock = find_socket_by_login(to);
    char line[512];
    snprintf(line, sizeof(line), "\033[1;34m[%s]\033[0m %s\n", from, text);

    if (to_sock != -1) {
        store_message(from, to, text);
        send(to_sock, line, strlen(line), 0);
    } else {
        store_message(from, to, text);
    }
}

void send_pending_messages(const char *login) {
    int client_fd = find_socket_by_login(login);
    if (client_fd == -1) {
        return; // użytkownik nie jest podłączony
    }
    for (int i = 0; i < message_count; ) {
        if (strcmp(messages[i].to, login) == 0) {
            char line[600];
            snprintf(line, sizeof(line), "\033[1;34m[%s]\033[0m %s\n", messages[i].from, messages[i].text);
            send(client_fd, line, strlen(line), 0);

            messages[i] = messages[message_count - 1];
            message_count--;
        } else {
            i++;
        }
    }

}


void *handle_client(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);

    printf("New client connected. Socket: %d\n", client_fd);

    char buffer[1024];
    int bytes_recv;

    char logged_as[32] = "";
    while(true){
        bytes_recv = recv(client_fd, buffer, 1024, 0);
        if (strcmp(buffer, "exit") == 0 || bytes_recv == 0) {
            break; 
        }
        
        printf("Client %d: %s\n", client_fd, buffer);

        if(strncmp(buffer, "send", 4) == 0){
            if (strlen(logged_as) == 0) {
                send(client_fd, "\033[1;33mFirst, log in\033[0m", 32, 0);
                continue;
            }
            char to_user[32], msg[512];
            sscanf(buffer + 5, "%s %[^\n]", to_user, msg);
            if(!find_login(to_user)){
                send(client_fd, "\033[1;33mThis user does not exist\033[0m", 45, 0);
                continue;
            }
            send_or_store_message(logged_as,to_user, msg);
            send(client_fd, "\033[1;33mMessage sent\033[0m\n", 32, 0);
        }
        if(strncmp(buffer, "get", 4) == 0){
            if (strlen(logged_as) == 0) {
                send(client_fd, "\033[1;33mFirst, log in\033[0m", 32, 0);
            } else {
                send_pending_messages(logged_as);
            }
        }
        

        int toLogin = 0;
        int toRegister = 0;

        if(strncmp(buffer, "login", 5) == 0){
            toLogin = 1;
        }
        if(strncmp(buffer, "register", 8) == 0){
            toRegister = 1;
        }

        if (toLogin || toRegister) {
            char* token = strtok(buffer, " ");
            token = strtok(NULL, " ");  
            char* username = token;
            token = strtok(NULL, " "); 
            char* password = token;

            if (username != nullptr && password != nullptr) {
                if(toLogin){
                    if (login_user(username, password)) {
                        strcpy(logged_as, username);
                        add_client(username, client_fd);

                        const char *msg = "\033[1;32mSuccesfully logged in\033[0m\n";
                        send(client_fd, msg, strlen(msg), 0);
                        printf("\033[1;33mClient logged in, Username: %s, Password: %s\033[0m\n", username, password);
                        
                    } else {
                        const char *msg = "\033[1;31mInvalind username or password, try again\033[0m\n";
                        send(client_fd, msg, strlen(msg), 0);
                    }
                }else if(toRegister){
                    if (register_user(username, password)) {
                        const char *msg = "\033[1;32mSuccesfully registered\033[0m\n";
                        send(client_fd, msg, strlen(msg), 0);
                    } else {
                        const char *msg = "\033[1;31mInvalind username or password, try again\033[0m\n";
                        send(client_fd, msg, strlen(msg), 0);
                    }
                    printf("\033[1;33mCreating account for Username: %s, Password: %s\033[0m\n", username, password);
                } 
            toLogin = 0;
            toRegister = 0;
            } else {
                    const char *msg = "\033[1;33mInvalid register/login format. Use: register/login <user> <password>\033[0m\n";
                    send(client_fd, msg, strlen(msg), 0);
                }
        }

    }

    close(client_fd);
    printf("The client is disconnected.\n");
    return NULL;
}

int main() {
    system("clear");
    struct addrinfo hints, *servinfo, *p;
    int sockfd;
    int yes = 1;
    int rv;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;       // IPv4 lub IPv6
    hints.ai_socktype = SOCK_STREAM;   // TCP
    hints.ai_flags = AI_PASSIVE;       // Nasłuchiwanie na wszystkich interfejsach

    if ((rv = getaddrinfo(NULL, PORT, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(rv));
        return 1;
    }

    for (p = servinfo; p != NULL; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1) {
            perror("socket");
            continue;
        }

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1) {
            perror("setsockopt");
            exit(1);
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            perror("bind");
            continue;
        }

        break;
    }

    if (p == NULL) {
        fprintf(stderr, "server: failed to bind\n");
        return 2;
    }

    freeaddrinfo(servinfo);

    if (listen(sockfd, BACKLOG) == -1) {
        perror("listen");
        exit(1);
    }

    printf("Server on port %s\n", PORT);

    while (1) {
        struct sockaddr_storage client_addr;
        socklen_t addr_size = sizeof(client_addr);

       int *client_sockfd = (int*)malloc(sizeof(int)); // alokujemy pamięć na socket klienta

        *client_sockfd = accept(sockfd, (struct sockaddr *)&client_addr, &addr_size);
        if (*client_sockfd == -1)
        {
        fprintf(stderr, "accept: %s\n", strerror(errno));
        return 1;
        }

        pthread_t tid;
        if (pthread_create(&tid, NULL, handle_client, client_sockfd) != 0) {
            perror("pthread_create");
            close(*client_sockfd);
            free(client_sockfd);
            continue;
        }

        pthread_detach(tid); 
    }

    return 0;
}
