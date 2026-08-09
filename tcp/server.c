#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define MYPORT "1738"
#define BACKLOG 10

//get the socket address in ip v4 or v6
void *get_in_addr(struct sockaddr *addr) {
    if (addr->sa_family == AF_INET) {
        return &(((struct sockaddr_in*) addr)->sin_addr);
    }
    return &(((struct sockaddr_in6*) addr)->sin6_addr);
}

int main(void) {
    //listener and client socket files
    int sockfd, new_fd;
    //hints is what we own - servinfo and p hold possible local addresses
    struct addrinfo hints, *servinfo, *p;
    //client address and size
    struct sockaddr_storage their_addr;
    socklen_t sin_size;
    //socket options and error check
    int yes = 1;
    int rv;
    //human readable ip and test message
    char s[INET6_ADDRSTRLEN];
    const char message[] = "Hello from the Beej TCP server running in Docker!";

    //set up and clear hints - guidance for bind
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    //get local server info
    if ((rv = getaddrinfo(NULL, MYPORT, &hints, &servinfo)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        return 1;
    }

    //loop through addresses until socket and bind work
    for (p = servinfo; p != NULL; p = p->ai_next) {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
            perror("server: socket");
            continue;
        }

        //allow quick restart on the same port
        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1) {
            perror("server: setsockopt");
            close(sockfd);
            freeaddrinfo(servinfo);
            return 1;
        }

        //bind socket to this local address
        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1) {
            close(sockfd);
            perror("server: bind");
            continue;
        }

        break;
    }

    //done with address list
    freeaddrinfo(servinfo);

    if (p == NULL) {
        fprintf(stderr, "server: failed to bind\n");
        return 2;
    }

    //listen for incoming clients
    if (listen(sockfd, BACKLOG) == -1) {
        perror("server: listen");
        close(sockfd);
        return 1;
    }

    printf("server: waiting for connections on port %s\n", MYPORT);
    fflush(stdout);

    //keep accepting clients
    while (1) {
        sin_size = sizeof their_addr;
        //blocks until a client connects
        new_fd = accept(sockfd, (struct sockaddr *)&their_addr, &sin_size);
        if (new_fd == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("server: accept");
            continue;
        }

        //get readable client ip
        inet_ntop(their_addr.ss_family,
                  get_in_addr((struct sockaddr *)&their_addr),
                  s,
                  sizeof s);
        printf("server: connection from %s\n", s);
        fflush(stdout);

        //send test message
        if (send(new_fd, message, strlen(message), 0) == -1) {
            perror("server: send");
        }

        close(new_fd);
    }
}
