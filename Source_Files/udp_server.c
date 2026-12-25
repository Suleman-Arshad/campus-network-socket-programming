/* udp_server.c
 * Build: gcc udp_server.c -o udp_server
 * Run  : ./udp_server
 */
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define PORT           6000
#define DROP_EVERY_4TH 1    /* set to 0 to disable simulated packet loss */

int main(void) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        printf("Socket creation failed\n");
        return 1;
    }

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = htonl(INADDR_ANY);
    srv.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
        printf("Bind failed\n");
        close(s);
        return 1;
    }

    printf("UDP server listening on port %d", PORT);
    if (DROP_EVERY_4TH) {
        printf(" (drop mode: every 4th seq gets no reply)");
    }
    printf("\n");

    int last = 0;
    char buf[1024];
    char reply[64];
    char ip[INET_ADDRSTRLEN];

    while (1) {
        struct sockaddr_in cli = {0};
        socklen_t len = sizeof(cli);
        ssize_t n = recvfrom(s, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&cli, &len);

        if (n < 0) {
            printf("Receive failed\n");
            continue;
        }

        buf[n] = '\0';
        inet_ntop(AF_INET, &cli.sin_addr, ip, sizeof(ip));

        int seq = -1;
        if (sscanf(buf, "SEQ %d", &seq) != 1 || seq < 0) {
            printf("From %s:%d malformed datagram: %s\n", ip, ntohs(cli.sin_port), buf);
            const char *err = "ERR malformed (expected: SEQ <n> <text>)";
            sendto(s, err, strlen(err), 0, (struct sockaddr *)&cli, len);
            continue;
        }

        printf("Server %d <- %s:%d  '%s'", PORT, ip, ntohs(cli.sin_port), buf);

        if (seq == 0 || seq <= last) {
            printf("  [REPEATED/OLD SEQUENCE %d]", seq);
        } else if (seq > last + 1) {
            printf("  [MISSING %d..%d]", last + 1, seq - 1);
        }

        if (seq > last) {
            last = seq;
        }
        printf("\n");

        if (DROP_EVERY_4TH && seq % 4 == 0) {
            printf("    (simulated loss - no reply for seq %d)\n", seq);
            continue;
        }

        snprintf(reply, sizeof(reply), "ACK %d", seq);
        sendto(s, reply, strlen(reply), 0, (struct sockaddr *)&cli, len);
    }

    close(s);
    return 0;
}