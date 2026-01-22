#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include <arpa/inet.h>
#include <netinet/in.h>

int getaddrinfo(const char *node,   // e.g. "www.example.com" or IP
                const char *service,  // e.g. "http" or port number
                const struct addrinfo *hints,
                struct addrinfo **res);

int main(){
    int status;
    struct addrinfo hints;
    struct addrinfo *servinfo;  // will point to the results

    memset(&hints, 0, sizeof hints); // make sure the struct is empty
    hints.ai_family = AF_UNSPEC;     // don't care IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM; // TCP stream sockets
    hints.ai_flags = AI_PASSIVE;     // fill in my IP for me

    if ((status = getaddrinfo("www.google.com", "80", &hints, &servinfo)) != 0) {
        fprintf(stderr, "gai error: %s\n", gai_strerror(status));
        exit(1);
    }
    // servinfo now points to a linked list of 1 or more
    // struct addrinfos

    // ... do everything until you don't need servinfo anymore ....
    struct addrinfo *p;
    int count = 0;

    // print all address info gathered
    for(p = servinfo; p != NULL; p = p->ai_next){
        void *addr;
        char *ipver;
        char ipstr[INET6_ADDRSTRLEN];
        struct sockaddr_in *ipv4;
        struct sockaddr_in6 *ipv6;

        // get the pointer to the address itself,
        // different fields in IPv4 and IPv6:
        if (p->ai_family == AF_INET) { // IPv4
            ipv4 = (struct sockaddr_in *)p->ai_addr; //typecast
            addr = &(ipv4->sin_addr);
            ipver = "IPv4";
        } else { // IPv6
            ipv6 = (struct sockaddr_in6 *)p->ai_addr;
            addr = &(ipv6->sin6_addr);
            ipver = "IPv6";
        }

        // convert the IP to a string and print it:
        inet_ntop(p->ai_family, addr, ipstr, sizeof ipstr);
        printf("  %s: %s\n", ipver, ipstr);
    }

    int socket_fd = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    // struct addrinfo* res6 = servinfo->ai_next;
    // int s1 = socket(res6->ai_family, res6->ai_socktype, res6->ai_protocol);

    // sockaddr_in cast of servinfo->ai_addr contains port number
    struct sockaddr_in* ipv4 = (struct sockaddr_in*) servinfo->ai_addr;
    printf("port: %d\n", ntohs(ipv4->sin_port));
    // to send to printf it must be in the form of host
    // to live in struct (hence the network) it must be in the form of network

    bind(socket_fd, servinfo->ai_addr, servinfo->ai_addrlen);
    connect(socket_fd, servinfo->ai_addr, servinfo->ai_addrlen);
    char* msg = "GET / HTTP/1.1\r\nHost: google.com\r\nConnection: close\r\n\r\n";
    int len, bytes_sent;
    len = strlen(msg);
    bytes_sent = send(socket_fd, msg, len, 0);
    printf("bytes sent: %d\n", bytes_sent);

    char buffer[4096];
    int bytes_received = recv(socket_fd, buffer, sizeof(buffer) - 1, 0);
    buffer[bytes_received] = '\0';

    printf("Response from Google:\n\n%s\n", buffer);

    // close(socket_fd);

    freeaddrinfo(servinfo); // free the linked-list
}