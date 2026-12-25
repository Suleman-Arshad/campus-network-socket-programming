/* tcp_client.c
 * Build: gcc tcp_client.c -o tcp_client
 * Run  : ./tcp_client
 */
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define PORT 5000

int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        printf("Socket creation failed\n");
        return 1;
    }

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &srv.sin_addr);

    if (connect(s, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
        printf("Connection failed\n");
        close(s);
        return 1;
    }

    printf("Connected. Type QUIT to exit.\n");
    char buf[1024];

    while (1) {
        printf("> ");
        if (!fgets(buf, sizeof(buf), stdin)) {
            break;
        }

        buf[strcspn(buf, "\r\n")] = '\0';
        if (strcasecmp(buf, "QUIT") == 0) {
            break;
        }

        size_t len = strlen(buf);
        buf[len] = '\n';
        if (send(s, buf, len + 1, 0) <= 0) {
            printf("Send failed\n");
            break;
        }

        ssize_t n = recv(s, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            printf("Server closed the connection\n");
            break;
        }

        buf[n] = '\0';
        printf("%s", buf);
    }

    close(s);
    return 0;
}
