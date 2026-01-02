#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/poll.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: %s <server_ip> <port>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) { perror("socket"); return 1; }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &address.sin_addr);

    printf("Connecting to server %s:%d...\n", server_ip, port);
    if (connect(sockfd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connect failed");
        return 1;
    }
    printf("Connected!\n");

    struct pollfd fds[2] = {
        {0, POLLIN, 0},    // stdin
        {sockfd, POLLIN, 0} // server socket
    };

    char buffer[256];

    printf("Client: ");
    fflush(stdout);

    while (1) { // chat loop
        poll(fds, 2, -1);

        // stdin ready → type message
        if (fds[0].revents & POLLIN) {
            int n = read(0, buffer, sizeof(buffer)-1);
            if (n > 0) {
                buffer[n] = '\0';
                if (buffer[n-1] == '\n') buffer[n-1] = '\0'; // remove Enter
                send(sockfd, buffer, strlen(buffer), 0);

                printf("Client: ");
                fflush(stdout);
            }
        }

        // server message
        if (fds[1].revents & POLLIN) {
            int n = recv(sockfd, buffer, sizeof(buffer)-1, 0);
            if (n <= 0) {
                printf("\nServer disconnected.\n");
                break; // exit chat loop
            }

            buffer[n] = '\0';
            printf("\nServer: %s", buffer);
            printf("Client: ");
            fflush(stdout);
        }
    }

    close(sockfd);
    return 0;
}
