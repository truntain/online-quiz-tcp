#include "net_client.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int net_connect(const char *ip, int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);

    if (inet_pton(AF_INET, ip, &addr.sin_addr) <= 0) {
        fprintf(stderr, "Invalid IP address: %s\n", ip);
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(fd);
        return -1;
    }

    return fd;
}

int net_send_cmd(int sockfd, const char *cmd) {
    return send_line(sockfd, cmd);
}

int net_recv_line(int sockfd, LineBuffer *lb, char *out, size_t out_size) {
    if (!lb || !out || out_size == 0) return -1;

    while (1) {
        if (lb_pop_line(lb, out, out_size)) {
            return 1;
        }
        int n = lb_recv_data(sockfd, lb);
        if (n == 0) {
            return 0;
        }
        if (n < 0) {
            return -1;
        }
    }
}

void net_disconnect(int sockfd) {
    if (sockfd >= 0) {
        close(sockfd);
    }
}
