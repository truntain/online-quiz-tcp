#ifndef AUTH_HANDLER_H
#define AUTH_HANDLER_H

#include "session.h"

/*
 * Auth command handlers.
 * Each handler sends the protocol response to `s->sockfd` and writes to server.log.
 */
void handle_register(ClientSession *s, const char *raw_line, const char *args);
void handle_login(ClientSession *s, ClientSession sessions[], int max_clients,
                  const char *raw_line, const char *args);
void handle_logout(ClientSession *s, ClientSession sessions[], int max_clients,
                   const char *raw_line);

#endif /* AUTH_HANDLER_H */
