/* udp_client.c
 * Build: gcc udp_client.c -o udp_client
 * Run  : ./udp_client
 */
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define SERVER_IP "127.0.0.1"
#define PORT      6000

int main(void) {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) {
        printf("Socket creation failed\n");
        return 1;
    }

    struct timeval tv = { .tv_sec = 2, .tv_usec = 0 };
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &srv.sin_addr);

    /* Sequence 1..8 with a duplicate 3 to demonstrate repeated sequence detection */
    int order[] = {1, 2, 3, 3, 4, 5, 6, 7, 8};
    int total = 9;
    int ok = 0;
    int lost = 0;

    char msg[256];
    char buf[1024];
    char fip[INET_ADDRSTRLEN];

    for (int k = 0; k < total; k++) {
        int seq = order[k];
        snprintf(msg, sizeof(msg), "SEQ %d hello from udp client", seq);
        sendto(s, msg, strlen(msg), 0, (struct sockaddr *)&srv, sizeof(srv));

        struct sockaddr_in me = {0};
        socklen_t ml = sizeof(me);
        getsockname(s, (struct sockaddr *)&me, &ml);
        printf("Client %d -> %s:%d  sent '%s'\n", ntohs(me.sin_port), SERVER_IP, PORT, msg);

        struct sockaddr_in from = {0};
        socklen_t fl = sizeof(from);
        ssize_t n = recvfrom(s, buf, sizeof(buf) - 1, 0, (struct sockaddr *)&from, &fl);

        if (n < 0) {
            printf("    TIMEOUT: no reply for seq %d within 2 s\n", seq);
            lost++;
            continue;
        }

        buf[n] = '\0';
        inet_ntop(AF_INET, &from.sin_addr, fip, sizeof(fip));

        int r = -1;
        sscanf(buf, "ACK %d", &r);
        printf("    reply from %s:%d  '%s'", fip, ntohs(from.sin_port), buf);

        if (r != seq) {
            printf("  [SEQUENCE MISMATCH: expected %d]", seq);
        }

        printf("\n");
        ok++;
    }

    printf("Summary: %d replies, %d timeouts, %d datagrams sent\n", ok, lost, total);
    close(s);
    return 0;
}