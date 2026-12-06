#ifndef NET_CLIENT_H
#define NET_CLIENT_H

#include <stddef.h>
#include "framing.h"

/* Connect to TCP server at ip:port. Returns sockfd >= 0 on success, -1 on error. */
int  net_connect(const char *ip, int port);

/* Send one command line (automatically appends '\n'). Returns 0 on success, -1 on error. */
int  net_send_cmd(int sockfd, const char *cmd);

/*
 * Blocking receive of one complete line from server using LineBuffer.
 * Returns:
 *   1 : line received into `out`
 *   0 : server closed connection
 *  -1 : error or overflow
 */
int  net_recv_line(int sockfd, LineBuffer *lb, char *out, size_t out_size);

void net_disconnect(int sockfd);

#endif /* NET_CLIENT_H */
