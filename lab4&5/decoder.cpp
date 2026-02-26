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

#define ROWS_SIZE 12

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

extern "C" int decoder(){ //DEKODER aka gracz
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

    char array[4];
    srand(time(0));
    for(int i=0;i<ROWS_SIZE;i++){
        
        for(int j=0;j<4;j++){
            int randomNum = rand() % 6 + 1;
            array[j] = randomNum;
        }

        
        send(sockfd, array, 4, 0);
        recv(sockfd, array, 2, 0);
        //printf("%d %d\n", array[0], array[1]);
        if(array[0]==4){
            break;
        }
    }
    
    freeaddrinfo(result);
    close(sockfd);
    return 0;
}