#ifndef SESSION_H
#define SESSION_H

#include "protocol.h"
#include "framing.h"

typedef struct {
    int        active;
    int        sockfd;
    char       ip[MAX_IP_LEN];
    int        port;
    LineBuffer lb;

    int        is_logged_in;
    char       username[MAX_USERNAME_LEN];
    int        current_room_id;    /* -1 if not in any exam room */
    int        active_practice_id; /* -1 if not in practice mode */
} ClientSession;

void           session_init_all(ClientSession sessions[], int max_clients);
ClientSession *session_add(ClientSession sessions[], int max_clients,
                           int sockfd, const char *ip, int port);
void           session_remove(ClientSession *s);
ClientSession *session_find_by_fd(ClientSession sessions[], int max_clients, int sockfd);
ClientSession *session_find_by_user(ClientSession sessions[], int max_clients, const char *username);
int            session_count_active(const ClientSession sessions[], int max_clients);

#endif /* SESSION_H */
