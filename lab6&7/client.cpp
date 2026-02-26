#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <netdb.h>
#define MAX_QUEUE 10

using namespace std;
volatile bool running = true;

int connect_attempt(int sockfd, const struct sockaddr* addr, socklen_t len, int max_attempts)
{
    for (int i = 0;i < max_attempts;++i)
    {
        if (connect(sockfd, addr, len) == -1)
        {
            fprintf(stderr, "connect: %s\n", strerror(errno));
            sleep(1);
        }
        else
        {
            printf("Connection successfull!\n");
            return 0;
        }
    }
    return -1;
}

void* receive_messages(void* sockfd) {
    int socket = *((int*)sockfd);
    char buffer[1024];

    while (running) {
        int bytes_received = recv(socket, buffer, 1024, 0);
        if (bytes_received > 0) {
            buffer[bytes_received] = '\0';
            printf("%s\n", buffer);
        }
        else if (bytes_received == 0) {
            printf("Disconnected\n");
            break;
        }
        else {
            perror("recv");
            break;
        }
    }
    return NULL;
}

int main(){ 
    system("clear");
    char hostname[1024];
    memset(hostname, 0, 1024);
    gethostname(hostname, 1024);
    struct addrinfo hints, *result = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int err_code = getaddrinfo(hostname, "2137", &hints, &result);
    if (err_code != 0)
    {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(err_code));
        return 1;
    }

    int sockfd = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (sockfd == -1)
    {
        fprintf(stderr, "socket: %s\n", strerror(errno));
        return 1;
    }

    if (connect_attempt(sockfd, result->ai_addr, result->ai_addrlen, 10) == -1)
    {
        fprintf(stderr, "connect: %s\n", strerror(errno));
        return 1;
    }

    pthread_t receiver_thread;
    pthread_create(&receiver_thread, NULL, receive_messages, (void*)&sockfd);

    char input[1024];
    
    system("clear");
    cout << "Welcome to GG\n";
    cout << "To register, enter: register <nick> <password>\n";
    cout << "To log in, enter: login <nick> <password>\n";
    cout << "To exit, enter: exit\n";
    while(true){
        cin.getline(input, 1024);

        if (strcmp(input, "exit") == 0) {
            running = false;
            shutdown(sockfd, SHUT_RDWR); 
            break; 
        }

        send(sockfd, input, 1024, 0);
    }
    pthread_join(receiver_thread, NULL);
    freeaddrinfo(result);
    close(sockfd);
    return 0;
}