#include "auth_handler.h"
#include "exam_handler.h"
#include "framing.h"
#include "logger.h"
#include "protocol.h"
#include "storage.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int is_valid_username(const char *u) {
    if (!u) return 0;
    size_t len = strlen(u);
    if (len < 3 || len >= MAX_USERNAME_LEN) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)u[i];
        if (!isalnum(c) && c != '_') {
            return 0;
        }
    }
    return 1;
}

static int is_valid_password(const char *p) {
    if (!p) return 0;
    size_t len = strlen(p);
    if (len < 3 || len >= MAX_PASSWORD_LEN) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)p[i];
        if (isspace(c) || c == DELIM_FIELD || c == DELIM_ITEM || c == DELIM_SUBFIELD) {
            return 0;
        }
    }
    return 1;
}

static int parse_two_args(const char *args, char *first, size_t first_sz,
                          char *second, size_t second_sz) {
    if (!args || args[0] == '\0') return -1;

    const char *bar = strchr(args, DELIM_FIELD);
    if (!bar) return -1;

    /* Reject extra delimiters */
    if (strchr(bar + 1, DELIM_FIELD) != NULL) return -1;

    size_t len1 = (size_t)(bar - args);
    size_t len2 = strlen(bar + 1);
    if (len1 == 0 || len2 == 0 || len1 >= first_sz || len2 >= second_sz) {
        return -1;
    }

    memcpy(first, args, len1);
    first[len1] = '\0';
    memcpy(second, bar + 1, len2 + 1);
    return 0;
}

void handle_register(ClientSession *s, const char *raw_line, const char *args) {
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];

    if (parse_two_args(args, username, sizeof(username), password, sizeof(password)) < 0 ||
        !is_valid_username(username) || !is_valid_password(password)) {
        send_line(s->sockfd, "400|INVALID_FORMAT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_FORMAT");
        return;
    }

    if (storage_user_exists(username)) {
        send_line(s->sockfd, "400|USERNAME_EXISTS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "USERNAME_EXISTS");
        return;
    }

    if (storage_add_user(username, password) < 0) {
        send_line(s->sockfd, "400|STORAGE_ERROR");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "STORAGE_ERROR");
        return;
    }

    send_line(s->sockfd, "200|REGISTER_OK");
    logger_log(s->ip, s->port, username, raw_line, CODE_OK, "REGISTER_OK");
}

void handle_login(ClientSession *s, ClientSession sessions[], int max_clients,
                  const char *raw_line, const char *args) {
    if (s->is_logged_in) {
        send_line(s->sockfd, "401|ALREADY_LOGGED_IN");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_UNAUTHORIZED, "SESSION_ALREADY_LOGGED_IN");
        return;
    }

    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];

    if (parse_two_args(args, username, sizeof(username), password, sizeof(password)) < 0) {
        send_line(s->sockfd, "400|INVALID_FORMAT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_FORMAT");
        return;
    }

    if (!storage_verify_user(username, password)) {
        send_line(s->sockfd, "401|INVALID_CREDENTIALS");
        logger_log(s->ip, s->port, username, raw_line, CODE_UNAUTHORIZED, "INVALID_CREDENTIALS");
        return;
    }

    if (session_find_by_user(sessions, max_clients, username) != NULL) {
        send_line(s->sockfd, "401|ALREADY_LOGGED_IN");
        logger_log(s->ip, s->port, username, raw_line, CODE_UNAUTHORIZED, "DUPLICATE_LOGIN_BLOCKED");
        return;
    }

    s->is_logged_in = 1;
    strncpy(s->username, username, sizeof(s->username) - 1);
    s->username[sizeof(s->username) - 1] = '\0';

    char resp[128];
    snprintf(resp, sizeof(resp), "200|LOGIN_OK|%s", s->username);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, "LOGIN_OK");
}

void handle_logout(ClientSession *s, ClientSession sessions[], int max_clients,
                   const char *raw_line) {
    if (!s->is_logged_in) {
        send_line(s->sockfd, "401|NOT_LOGGED_IN");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_UNAUTHORIZED, "NOT_LOGGED_IN");
        return;
    }

    char prev_user[MAX_USERNAME_LEN];
    strncpy(prev_user, s->username, sizeof(prev_user) - 1);
    prev_user[sizeof(prev_user) - 1] = '\0';

    /* Notify exam subsystem to clean up any waiting/ongoing room state */
    exam_on_disconnect(s, sessions, max_clients);

    s->is_logged_in = 0;
    s->username[0] = '\0';
    s->current_room_id = -1;
    s->active_practice_id = -1;

    send_line(s->sockfd, "200|LOGOUT_OK");
    logger_log(s->ip, s->port, prev_user, raw_line, CODE_OK, "LOGOUT_OK");
}
