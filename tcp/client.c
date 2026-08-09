#include <stdio.h>      // printf, fprintf, perror
#include <stdlib.h>     // exit, malloc, free
#include <string.h>     // memset, strlen, strerror
#include <unistd.h>     // close, read, write
#include <errno.h>      // errno

#include <sys/types.h>  // older systems need it before socket.h
#include <sys/socket.h> // socket, bind, listen, accept, connect, send, recv
#include <netinet/in.h> // sockaddr_in, sockaddr_in6, IPPROTO_*
#include <arpa/inet.h>  // inet_ntop, inet_pton, htons, ntohs
#include <netdb.h>      // getaddrinfo, gai_strerror, struct addrinfo

#include <sys/wait.h>   // waitpid — for fork() server reaping zombies
#include <signal.h>     // sigaction — same
#include <sys/select.h> // select, fd_set — for select() server
#include <poll.h>       // poll, struct pollfd — for poll() server
#include <fcntl.h>      // fcntl — non-blocking sockets

#define MYPORT "1738"
#define MAXDATASIZE 1000

//get the socket address in ip v4 or v6 - used for actually creating server connection
void *get_in_addr(struct sockaddr *addr) {
    if (addr->sa_family == AF_INET) {
        return &(((struct sockaddr_in*) addr)->sin_addr);
    }
    return &(((struct sockaddr_in6*) addr)-> sin6_addr);
}

int main(int argc, char *argv[]) {
    //
    int sockfd, numbytes;
    // buffer and size
    char buffer[MAXDATASIZE];
    // hints is what we own - server info and p are heap for allocation
    struct addrinfo hints, *servinfo , *p;
    // return value for error check
    int rv;
    // buffer for human readable string of ip address
    char s[INET6_ADDRSTRLEN];

    //defensive input handling
    if (argc != 2) {
        fprintf(stderr, "bad program parameters\n");
        exit(1);
    }
    
    //set up and clear hints - used as guidance for the coming
    //try a socket that fits hints and connect loop
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    //try getting server info 
    if ((rv = getaddrinfo(argv[1], MYPORT, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        return 1;
    }
    
    //set up client sockets

    //1. loop through all that we have
    for (p = servinfo; p != NULL; p = p->ai_next) {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
            perror("client: socket");
            continue;
        }
        //get the presentation of the attempted connection socket
        inet_ntop(p->ai_family, get_in_addr((struct sockaddr *) p->ai_addr), s, sizeof s);
        printf("client: connecting to %s\n", s);

        //try to make a connection - take socket and dial host at this address
        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            perror("client: connect");
            close(sockfd);
            continue;
        }

        break;
    }
    
    if (p == NULL) {
        fprintf(stderr, "client: failed to connect\n");
        return 2;
    }

    //get the presentation of the connected socket
    inet_ntop(p->ai_family, get_in_addr((struct sockaddr *) p->ai_addr), s, sizeof s);
    printf("client: connected to %s\n", s);

    //done
    freeaddrinfo(servinfo);

    //test read - 0 means flag
    //blocks by sleeping process until kernel recieves info and triggers wakeup syscall
    if ((numbytes = recv(sockfd, buffer, MAXDATASIZE-1, 0)) == -1) {
        perror("recv");
        exit(1);
    }

    //set end to treat buf as string
    buffer[numbytes] = '\0';

    printf("client: received '%s'\n",buffer);

    close(sockfd);

    return 0;
}
