#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include <arpa/inet.h>
#include <netinet/in.h>

#include <unistd.h>

int main(){
    int sockfd, clientfd;
    struct sockaddr_storage client_addr;
    socklen_t addr_size;
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof hints); // 0 out hints

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM; // tcp
    // for udp, we have SOCK_DGRAM
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, "3490", &hints, &res);
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

    bind(sockfd, res->ai_addr, res->ai_addrlen);

    listen(sockfd, 10);

    addr_size = sizeof client_addr;
    while(1){
        clientfd = accept(sockfd, (struct sockaddr*) &client_addr, &addr_size);
        for(int i = 0; i < 10; i++){
            char* msg = "hello world\n";
            int bytes_sent = send(clientfd, msg, strlen(msg), 0);
            sleep(2);
            printf("bytes sent: %d\n", bytes_sent);
        }
        close(clientfd);
    }
    close(sockfd);
}