#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define MYPORT "1738"
#define BACKLOG 10

static void *get_in_addr(struct sockaddr *address) {
    if (address->sa_family == AF_INET) {
        return &(((struct sockaddr_in *)address)->sin_addr);
    }

    return &(((struct sockaddr_in6 *)address)->sin6_addr);
}

int main(void) {
    int listener;
    int yes = 1;
    int status;
    struct addrinfo hints;
    struct addrinfo *server_info;
    struct addrinfo *candidate;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    status = getaddrinfo(NULL, MYPORT, &hints, &server_info);
    if (status != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 1;
    }

    for (candidate = server_info; candidate != NULL; candidate = candidate->ai_next) {
        listener = socket(candidate->ai_family,
                          candidate->ai_socktype,
                          candidate->ai_protocol);
        if (listener == -1) {
            perror("server: socket");
            continue;
        }

        if (setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1) {
            perror("server: setsockopt");
            close(listener);
            freeaddrinfo(server_info);
            return 1;
        }

        if (bind(listener, candidate->ai_addr, candidate->ai_addrlen) == -1) {
            close(listener);
            perror("server: bind");
            continue;
        }

        break;
    }

    freeaddrinfo(server_info);

    if (candidate == NULL) {
        fprintf(stderr, "server: failed to bind\n");
        return 2;
    }

    if (listen(listener, BACKLOG) == -1) {
        perror("server: listen");
        close(listener);
        return 1;
    }

    printf("server: waiting for connections on port %s\n", MYPORT);
    fflush(stdout);

    for (;;) {
        struct sockaddr_storage client_address;
        socklen_t address_size = sizeof client_address;
        char address_text[INET6_ADDRSTRLEN];
        const char message[] = "Hello from the Beej TCP server running in Docker!";

        int connection = accept(listener,
                                (struct sockaddr *)&client_address,
                                &address_size);
        if (connection == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("server: accept");
            continue;
        }

        inet_ntop(client_address.ss_family,
                  get_in_addr((struct sockaddr *)&client_address),
                  address_text,
                  sizeof address_text);
        printf("server: connection from %s\n", address_text);
        fflush(stdout);

        if (send(connection, message, strlen(message), 0) == -1) {
            perror("server: send");
        }

        close(connection);
    }
}
