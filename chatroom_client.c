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

int main(int argc, char** argv){
    char* host_ip_str[INET6_ADDRSTRLEN];
    int host_port;

    char alias_buff[128];
    printf("Enter your alias: ");
    fscanf(stdin, "%s", alias_buff);

    // send AUTH

    printf("Menu: \n1.\tCreate new chatroom\n2.\tJoin existing chatroom");
    char input = getchar();
    char chatroom_id[11];
    switch (input)
    {
    case 49:
        // send CREATE

        break;

    case 50:
        fscanf(stdin, "%s", chatroom_id);
        // send JOIN
        break;

    default:
        printf("invalid input\n");
        break;
    }
    // start ncurses window
}