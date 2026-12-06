#include "session.h"

#include <string.h>
#include <unistd.h>

void session_init_all(ClientSession sessions[], int max_clients) {
    for (int i = 0; i < max_clients; i++) {
        memset(&sessions[i], 0, sizeof(ClientSession));
        sessions[i].sockfd = -1;
        sessions[i].current_room_id = -1;
        sessions[i].active_practice_id = -1;
        lb_init(&sessions[i].lb);
    }
}

ClientSession *session_add(ClientSession sessions[], int max_clients,
                           int sockfd, const char *ip, int port) {
    for (int i = 0; i < max_clients; i++) {
        if (!sessions[i].active) {
            memset(&sessions[i], 0, sizeof(ClientSession));
            sessions[i].active = 1;
            sessions[i].sockfd = sockfd;
            if (ip) {
                strncpy(sessions[i].ip, ip, sizeof(sessions[i].ip) - 1);
            }
            sessions[i].port = port;
            sessions[i].is_logged_in = 0;
            sessions[i].username[0] = '\0';
            sessions[i].current_room_id = -1;
            sessions[i].active_practice_id = -1;
            lb_init(&sessions[i].lb);
            return &sessions[i];
        }
    }
    return NULL;
}

void session_remove(ClientSession *s) {
    if (!s || !s->active) return;

    if (s->sockfd >= 0) {
        close(s->sockfd);
    }
    memset(s, 0, sizeof(ClientSession));
    s->sockfd = -1;
    s->current_room_id = -1;
    s->active_practice_id = -1;
    lb_init(&s->lb);
}

ClientSession *session_find_by_fd(ClientSession sessions[], int max_clients, int sockfd) {
    for (int i = 0; i < max_clients; i++) {
        if (sessions[i].active && sessions[i].sockfd == sockfd) {
            return &sessions[i];
        }
    }
    return NULL;
}

ClientSession *session_find_by_user(ClientSession sessions[], int max_clients, const char *username) {
    if (!username || username[0] == '\0') return NULL;
    for (int i = 0; i < max_clients; i++) {
        if (sessions[i].active && sessions[i].is_logged_in &&
            strcmp(sessions[i].username, username) == 0) {
            return &sessions[i];
        }
    }
    return NULL;
}

int session_count_active(const ClientSession sessions[], int max_clients) {
    int count = 0;
    for (int i = 0; i < max_clients; i++) {
        if (sessions[i].active) {
            count++;
        }
    }
    return count;
}
