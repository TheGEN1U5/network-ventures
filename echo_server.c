#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netdb.h>
#include <errno.h>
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

    getaddrinfo(NULL, "3491", &hints, &res);
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

    bind(sockfd, res->ai_addr, res->ai_addrlen);

    listen(sockfd, 10);

    addr_size = sizeof client_addr;
    printf("Running server...\n");
    while(1){
        clientfd = accept(sockfd, (struct sockaddr*) &client_addr, &addr_size);

        int client_pid = fork();
        if (client_pid == 0){
            close(sockfd);

            // identification of connection
            struct sockaddr *sa = (struct sockaddr *)&client_addr;
            char ip_str[INET6_ADDRSTRLEN];
            void *addr;
            char *ip_ver;

            if (sa->sa_family == AF_INET) {
                struct sockaddr_in *ipv4 = (struct sockaddr_in *)sa;
                addr = &(ipv4->sin_addr);
                ip_ver = "IPv4";
            } else { // IPv6
                struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)sa;
                addr = &(ipv6->sin6_addr);
                ip_ver = "IPv6";
            }

            inet_ntop(sa->sa_family, addr, ip_str, sizeof(ip_str));
            printf("Connection from %s: %s\n", ip_ver, ip_str);

            // timeout
            struct timeval timeout;
            timeout.tv_sec = 10;  // 10 seconds timeout
            timeout.tv_usec = 0;

            if (setsockopt(clientfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
                perror("setsockopt failed");
            }

            // server code
            while(1){
                char buff[4096];
                int bytes_recvd = recv(clientfd, buff, 4096, 0);
                char ret[] = "helllo";
                if (bytes_recvd > 0){
                    send(clientfd, ret, strlen(buff), 0);
                }else if (bytes_recvd == 0){
                    printf("client closed connection\n");
                    break;
                }else{
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        printf("Connection timed out. Closing with %s.\n", ip_str);
                    } else {
                        perror("recv error");
                    }
                    break;
                }
            }

            close(clientfd);
            exit(0);
        }else{
            close(clientfd);
        }


    }
}