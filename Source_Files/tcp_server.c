/* tcp_server.c
 * Operations: ECHO <text>, UPPER <text>, TIME, COUNT
 * Build: gcc -pthread tcp_server.c -o tcp_server
 * Run  : ./tcp_server
 */
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <pthread.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PORT 5000

static int served = 0;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;

static void handle(char *line, char *out, size_t out_sz) {
    size_t len = strlen(line);
    while (len > 0 && isspace((unsigned char)line[len - 1])) {
        line[--len] = '\0';
    }

    while (*line && isspace((unsigned char)*line)) {
        line++;
    }

    if (*line == '\0') {
        snprintf(out, out_sz, "ERR empty request\n");
        return;
    }

    char cmd[32] = {0};
    char arg[1024] = {0};
    sscanf(line, "%31s %1023[^\n]", cmd, arg);

    for (char *p = cmd; *p; p++) {
        *p = (char)toupper((unsigned char)*p);
    }

    if (strcmp(cmd, "ECHO") == 0) {
        if (!arg[0]) {
            snprintf(out, out_sz, "ERR ECHO needs text\n");
            return;
        }
        pthread_mutex_lock(&mtx);
        served++;
        pthread_mutex_unlock(&mtx);
        snprintf(out, out_sz, "OK %s\n", arg);
    } else if (strcmp(cmd, "UPPER") == 0) {
        if (!arg[0]) {
            snprintf(out, out_sz, "ERR UPPER needs text\n");
            return;
        }
        for (char *p = arg; *p; p++) {
            *p = (char)toupper((unsigned char)*p);
        }
        pthread_mutex_lock(&mtx);
        served++;
        pthread_mutex_unlock(&mtx);
        snprintf(out, out_sz, "OK %s\n", arg);
    } else if (strcmp(cmd, "TIME") == 0) {
        if (arg[0]) {
            snprintf(out, out_sz, "ERR TIME takes no argument\n");
            return;
        }
        time_t t = time(NULL);
        char tbuf[64];
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", localtime(&t));
        pthread_mutex_lock(&mtx);
        served++;
        pthread_mutex_unlock(&mtx);
        snprintf(out, out_sz, "OK %s\n", tbuf);
    } else if (strcmp(cmd, "COUNT") == 0) {
        if (arg[0]) {
            snprintf(out, out_sz, "ERR COUNT takes no argument\n");
            return;
        }
        pthread_mutex_lock(&mtx);
        int n = ++served;
        pthread_mutex_unlock(&mtx);
        snprintf(out, out_sz, "OK %d requests served so far\n", n);
    } else {
        snprintf(out, out_sz, "ERR unsupported command '%s' (use ECHO, UPPER, TIME, COUNT)\n", cmd);
    }
}

static void *worker(void *arg) {
    int fd = *(int *)arg;
    free(arg);

    char buf[1024];
    char reply[1100];
    ssize_t n;

    while ((n = recv(fd, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[n] = '\0';
        char *line = strtok(buf, "\n");
        while (line != NULL) {
            handle(line, reply, sizeof(reply));
            send(fd, reply, strlen(reply), 0);
            line = strtok(NULL, "\n");
        }
    }

    close(fd);
    return NULL;
}

int main(void) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        printf("Socket creation failed\n");
        return 1;
    }

    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = htonl(INADDR_ANY);
    srv.sin_port = htons(PORT);

    if (bind(s, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
        printf("Bind failed\n");
        close(s);
        return 1;
    }

    if (listen(s, 16) < 0) {
        printf("Listen failed\n");
        close(s);
        return 1;
    }

    printf("TCP server listening on port %d\n", PORT);

    while (1) {
        int *fd = malloc(sizeof(int));
        if (fd == NULL) {
            continue;
        }

        struct sockaddr_in cli;
        socklen_t cli_len = sizeof(cli);
        *fd = accept(s, (struct sockaddr *)&cli, &cli_len);
        if (*fd < 0) {
            free(fd);
            continue;
        }

        char cip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &cli.sin_addr, cip, sizeof(cip));
        printf("Client connected: %s:%d\n", cip, ntohs(cli.sin_port));

        pthread_t t;
        if (pthread_create(&t, NULL, worker, fd) == 0) {
            pthread_detach(t);
        } else {
            close(*fd);
            free(fd);
        }
    }

    close(s);
    return 0;
}
