#include <sys/socket.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <sys/poll.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <port>\n", argv[0]);
        return 1;
    }

    int port = atoi(argv[1]);

	int sockfd = socket(AF_INET, SOCK_STREAM, 0);   // create an TCP socker in IPv4

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = INADDR_ANY;

    bind(sockfd, &address, sizeof(address));    // attach socket to port argv[1]

    listen(sockfd, 10);

    printf("Server listening on port %d...\n", port);

    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while (1) { // outer loop → keep server alive
        printf("Waiting for a client...\n");
        int clientfd = accept(sockfd, (struct sockaddr *)&client_addr, &client_len);
        if (clientfd < 0) {
            perror("accept failed");
            continue;
        }

        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
        printf("%s:%d connected\n", ip, ntohs(client_addr.sin_port));

        struct pollfd fds[2] = {
            {0, POLLIN, 0},        // stdin
            {clientfd, POLLIN, 0}  // client socket
        };

        printf("Server: ");
        fflush(stdout);

        // inner loop → chat with one client
        char buffer[256];
        while (1) {
            poll(fds, 2, -1);

            // server typing
            if (fds[0].revents & POLLIN) {
                int n = read(0, buffer, sizeof(buffer)-1);
                if (n > 0) {
                    buffer[n] = '\0';
                    send(clientfd, buffer, n, 0);
                    printf("Server: ");
                    fflush(stdout);
                }
            }

            // client message
            if (fds[1].revents & POLLIN) {
                int n = recv(clientfd, buffer, sizeof(buffer)-1, 0);
                if (n <= 0) {
                    printf("\nClient disconnected.\n");
                    break; // exit inner chat loop
                }

                buffer[n] = '\0';
                printf("\rClient: %s\n", buffer);
                printf("Server: ");
                fflush(stdout);
            }
        }

        close(clientfd); // close client socket, but keep server alive
    }

    // we never actually reach here
    close(sockfd);
    return 0;
}