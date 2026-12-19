#include "framing.h"

#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

void lb_init(LineBuffer *lb) {
    if (!lb) return;
    lb->len = 0;
    lb->buf[0] = '\0';
}

int lb_recv_data(int sockfd, LineBuffer *lb) {
    if (sockfd < 0 || !lb) return -1;

    if (lb->len >= sizeof(lb->buf) - 1) {
        /* Buffer full without a newline delimiter */
        return -2;
    }

    size_t space = (sizeof(lb->buf) - 1) - lb->len;
    ssize_t n;
    do {
        n = recv(sockfd, lb->buf + lb->len, space, 0);
    } while (n < 0 && errno == EINTR);

    if (n < 0) {
        return -1;
    }
    if (n == 0) {
        return 0;
    }

    lb->len += (size_t)n;
    lb->buf[lb->len] = '\0';
    return (int)n;
}

int lb_pop_line(LineBuffer *lb, char *out, size_t out_size) {
    if (!lb || !out || out_size == 0 || lb->len == 0) {
        return 0;
    }

    char *nl = (char *)memchr(lb->buf, '\n', lb->len);
    if (!nl) {
        return 0;
    }

    size_t line_len = (size_t)(nl - lb->buf);
    size_t copy_len = line_len;

    /* Strip trailing '\r' if CRLF was used */
    if (copy_len > 0 && lb->buf[copy_len - 1] == '\r') {
        copy_len--;
    }

    if (copy_len >= out_size) {
        copy_len = out_size - 1;
    }

    memcpy(out, lb->buf, copy_len);
    out[copy_len] = '\0';

    /* Shift remaining bytes after '\n' to the start of the buffer */
    size_t consumed = line_len + 1;
    size_t remaining = lb->len - consumed;
    if (remaining > 0) {
        memmove(lb->buf, lb->buf + consumed, remaining);
    }
    lb->len = remaining;
    lb->buf[lb->len] = '\0';

    return 1;
}

int send_all(int sockfd, const char *data, size_t len) {
    if (sockfd < 0 || (!data && len > 0)) return -1;
    size_t total = 0;
    while (total < len) {
        ssize_t n;
        do {
            n = send(sockfd, data + total, len - total, MSG_NOSIGNAL);
        } while (n < 0 && errno == EINTR);

        if (n <= 0) {
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

int send_line(int sockfd, const char *line) {
    if (sockfd < 0 || !line) return -1;

    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        return send_all(sockfd, line, len);
    }

    if (len > 0) {
        if (send_all(sockfd, line, len) < 0) {
            return -1;
        }
    }
    return send_all(sockfd, "\n", 1);
}
