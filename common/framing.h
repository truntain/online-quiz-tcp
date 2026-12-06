#ifndef FRAMING_H
#define FRAMING_H

#include <stddef.h>
#include "protocol.h"

typedef struct {
    char   buf[MAX_LINE_LEN];
    size_t len;
} LineBuffer;

/* Initialize/reset a per-connection line buffer */
void lb_init(LineBuffer *lb);

/*
 * Receive available bytes from sockfd into lb.
 * Returns:
 *   > 0 : number of bytes received
 *     0 : peer closed connection cleanly
 *    -1 : recv() error (check errno)
 *    -2 : buffer full without finding '\n' (protocol/line overflow)
 */
int lb_recv_data(int sockfd, LineBuffer *lb);

/*
 * Pop one complete line (delimited by '\n', optional '\r' stripped) from lb.
 * Returns:
 *     1 : a complete line was extracted into `out` (null-terminated)
 *     0 : no complete line available yet
 */
int lb_pop_line(LineBuffer *lb, char *out, size_t out_size);

/* Send exactly `len` bytes over TCP socket. Returns 0 on success, -1 on error. */
int send_all(int sockfd, const char *data, size_t len);

/* Send a line (automatically appends '\n' if missing). Returns 0 on success, -1 on error. */
int send_line(int sockfd, const char *line);

#endif /* FRAMING_H */
