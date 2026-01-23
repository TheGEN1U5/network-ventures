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

#include <time.h>
#include <poll.h>

#include <unistd.h>

#define MAX_CLIENTS 101
typedef struct {
    int fd;
    struct sockaddr_storage client_addr;
    socklen_t addr_size;
    time_t last_active;
} client_info;

typedef struct {
    struct pollfd ufds[MAX_CLIENTS];
    client_info clients[MAX_CLIENTS];
    int fd_count;

} server_state_t;

int connect_client(server_state_t* server, int sockfd, int* clientfd){
    int fd_count = server->fd_count;
    socklen_t addr_size;
    *clientfd = accept(sockfd, (struct sockaddr*) &(server->clients[fd_count].client_addr), &addr_size);
    server->ufds[fd_count].fd = *clientfd;
    server->ufds[fd_count].events = POLLIN;

    server->clients[fd_count].fd = *clientfd;
    server->clients[fd_count].last_active = time(NULL);
    (server->fd_count)++;

    // identification of connection
    struct sockaddr *sa = (struct sockaddr *)&(server->clients[fd_count].client_addr);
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
}

int close_connection(server_state_t* server, int* i){
    close(server->ufds[*i].fd);
    server->clients[*i] = server->clients[server->fd_count - 1];
    server->ufds[*i] = server->ufds[server->fd_count - 1];
    (server->fd_count)--;
    (*i)--;
}

int main(){
    server_state_t server = {0};
    int sockfd;

    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof hints); // 0 out hints

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM; // tcp
    // for udp, we have SOCK_DGRAM
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, "3491", &hints, &res);

    // poll client array

    for(int i = 0; i < MAX_CLIENTS; i++){
        server.ufds[i].fd = -1;
    }

    // connection
    sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    bind(sockfd, res->ai_addr, res->ai_addrlen);
    listen(sockfd, 10);
    printf("Running server...\n");

    server.ufds[0].fd = sockfd;
    server.ufds[0].events = POLLIN;
    server.fd_count++;


    while(1){

        int poll_count = poll(server.ufds, server.fd_count, 60); // -1 to wait infintely before closing monitoring

        // error
        if (poll_count == -1) break;

        for(int i = 0; i < server.fd_count; i++){
            if((server.ufds[i].revents & POLLIN) == 0) continue;


            // listener socket
            if(server.ufds[i].fd == sockfd){
                int clientfd;
                connect_client(&server, sockfd, &clientfd);
            }

            // regular client
            else{
                int clientfd = server.ufds[i].fd;
                char buff[4096];
                char to_send[4096];

                // recv
                int bytes_recvd = recv(clientfd, buff, 4096, 0);

                // clean msg
                if(buff[bytes_recvd - 1] == '\n') buff[bytes_recvd - 1] = 0;
                if(buff[bytes_recvd - 2] == '\r') buff[bytes_recvd - 2] = 0;

                // prepare sending msg
                strcpy(to_send, buff);
                to_send[strlen(buff)] = '\n';
                to_send[strlen(buff) + 1] = 0;

                if (bytes_recvd > 0){
                    if(strcmp("exit", buff) == 0){
                        close_connection(&server, &i);
                        continue;
                    }
                    send(clientfd, to_send, strlen(to_send), 0);
                }else if (bytes_recvd == 0){
                    printf("client closed connection\n");
                    close_connection(&server, &i);
                    continue;
                }else{
                    printf("error occurred\n");
                    close_connection(&server, &i);
                    continue;
                }
            }

        }






        // int client_pid = fork();
        // if (client_pid == 0){
        //     close(sockfd);

        //
        //     // timeout
        //     struct timeval timeout;
        //     timeout.tv_sec = 10;  // 10 seconds timeout
        //     timeout.tv_usec = 0;

        //     if (setsockopt(clientfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        //         perror("setsockopt failed");
        //     }

        //     // server code
        //     while(1){
        //
        //     }

        //     close(clientfd);
        //     exit(0);
        // }else{
        //     close(clientfd);
        // }


    }
}