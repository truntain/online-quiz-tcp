#include "room_manager.h"
#include "framing.h"
#include "logger.h"
#include "storage.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ExamRoom g_rooms[MAX_ROOMS];
static int      g_room_count = 0;
static int      g_next_room_id = 1;

static const char *room_status_to_str(RoomStatus st) {
    switch (st) {
        case ROOM_WAITING:  return "WAITING";
        case ROOM_ONGOING:  return "ONGOING";
        case ROOM_FINISHED: return "FINISHED";
        default:            return "UNKNOWN";
    }
}

static const char *submit_status_to_str(SubmitStatus st) {
    switch (st) {
        case SUBMIT_EARLY:   return "EARLY";
        case SUBMIT_TIMEOUT: return "TIMEOUT";
        default:             return "NONE";
    }
}

static int is_valid_room_name(const char *name) {
    if (!name) return 0;
    size_t len = strlen(name);
    if (len == 0 || len >= MAX_ROOM_NAME_LEN) return 0;

    int has_non_space = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (c == DELIM_FIELD || c == DELIM_ITEM || c == DELIM_SUBFIELD ||
            c == '\r' || c == '\n') {
            return 0;
        }
        if (!isspace(c)) {
            has_non_space = 1;
        }
    }
    return has_non_space;
}

static int parse_positive_int(const char *s, int *out) {
    if (!s || s[0] == '\0' || !out) return -1;
    long val = 0;
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (!isdigit((unsigned char)s[i])) {
            return -1;
        }
        val = val * 10 + (s[i] - '0');
        if (val > 1000000) {
            return -1;
        }
    }
    if (val <= 0) return -1;
    *out = (int)val;
    return 0;
}

static int parse_three_args(const char *args,
                            char *a1, size_t a1_sz,
                            char *a2, size_t a2_sz,
                            char *a3, size_t a3_sz) {
    if (!args || args[0] == '\0') return -1;

    const char *bar1 = strchr(args, DELIM_FIELD);
    if (!bar1) return -1;

    const char *bar2 = strchr(bar1 + 1, DELIM_FIELD);
    if (!bar2) return -1;

    /* Reject extra delimiters */
    if (strchr(bar2 + 1, DELIM_FIELD) != NULL) return -1;

    size_t len1 = (size_t)(bar1 - args);
    size_t len2 = (size_t)(bar2 - (bar1 + 1));
    size_t len3 = strlen(bar2 + 1);
    if (len1 == 0 || len2 == 0 || len3 == 0 ||
        len1 >= a1_sz || len2 >= a2_sz || len3 >= a3_sz) {
        return -1;
    }

    memcpy(a1, args, len1);
    a1[len1] = '\0';
    memcpy(a2, bar1 + 1, len2);
    a2[len2] = '\0';
    memcpy(a3, bar2 + 1, len3 + 1);
    return 0;
}

static void init_player_slot(RoomPlayer *p, const char *username) {
    memset(p, 0, sizeof(RoomPlayer));
    strncpy(p->username, username, sizeof(p->username) - 1);
    p->username[sizeof(p->username) - 1] = '\0';
    p->submitted = 0;
    p->score = 0;
    p->submit_status = SUBMIT_NONE;
    memset(p->answers, 'N', sizeof(p->answers));
}

static int find_room_index(int room_id) {
    for (int i = 0; i < g_room_count; i++) {
        if (g_rooms[i].summary.room_id == room_id) {
            return i;
        }
    }
    return -1;
}

static void remove_room_at(int idx) {
    if (idx < 0 || idx >= g_room_count) return;
    for (int i = idx; i < g_room_count - 1; i++) {
        g_rooms[i] = g_rooms[i + 1];
    }
    g_room_count--;
    memset(&g_rooms[g_room_count], 0, sizeof(ExamRoom));
}

int room_manager_init(void) {
    memset(g_rooms, 0, sizeof(g_rooms));
    g_room_count = 0;
    g_next_room_id = 1;

    RoomSummary loaded[MAX_ROOMS];
    int loaded_count = storage_load_room_history(loaded, MAX_ROOMS);

    for (int i = 0; i < loaded_count && g_room_count < MAX_ROOMS; i++) {
        ExamRoom *room = &g_rooms[g_room_count];
        memset(room, 0, sizeof(ExamRoom));
        room->summary = loaded[i];

        ResultEntry results[MAX_ROOM_PLAYERS];
        int rcount = storage_load_room_results(loaded[i].room_id, results, MAX_ROOM_PLAYERS);
        room->summary.player_count = rcount;
        for (int j = 0; j < rcount; j++) {
            init_player_slot(&room->players[j], results[j].username);
            room->players[j].submitted = 1;
            room->players[j].score = results[j].score;
            room->players[j].submit_status = results[j].submit_status;
        }

        if (loaded[i].room_id >= g_next_room_id) {
            g_next_room_id = loaded[i].room_id + 1;
        }
        g_room_count++;
    }

    return 0;
}

ExamRoom *room_find_by_id(int room_id) {
    int idx = find_room_index(room_id);
    if (idx < 0) return NULL;
    return &g_rooms[idx];
}

ExamRoom *room_get_all(int *out_count) {
    if (out_count) {
        *out_count = g_room_count;
    }
    return g_rooms;
}

int room_find_player_index(const ExamRoom *room, const char *username) {
    if (!room || !username || username[0] == '\0') return -1;
    for (int i = 0; i < room->summary.player_count; i++) {
        if (strcmp(room->players[i].username, username) == 0) {
            return i;
        }
    }
    return -1;
}

int room_is_host(const ExamRoom *room, const char *username) {
    if (!room || !username || username[0] == '\0') return 0;
    return strcmp(room->summary.host_username, username) == 0;
}

int room_save_finished_to_history(const ExamRoom *room) {
    if (!room) return -1;

    ResultEntry results[MAX_ROOM_PLAYERS];
    int count = room->summary.player_count;
    if (count > MAX_ROOM_PLAYERS) {
        count = MAX_ROOM_PLAYERS;
    }

    for (int i = 0; i < count; i++) {
        memset(&results[i], 0, sizeof(ResultEntry));
        strncpy(results[i].username, room->players[i].username, sizeof(results[i].username) - 1);
        results[i].score = room->players[i].score;
        results[i].total_questions = room->summary.num_questions;
        results[i].submit_status = room->players[i].submit_status;
    }

    return storage_append_room_history(&room->summary, results, count);
}

static void remove_waiting_player(int room_idx, ClientSession *s,
                                  ClientSession sessions[], int max_clients) {
    ExamRoom *room = &g_rooms[room_idx];
    int room_id = room->summary.room_id;
    int pidx = room_find_player_index(room, s->username);
    int was_host = room_is_host(room, s->username);

    if (pidx >= 0) {
        for (int i = pidx; i < room->summary.player_count - 1; i++) {
            room->players[i] = room->players[i + 1];
        }
        room->summary.player_count--;
        memset(&room->players[room->summary.player_count], 0, sizeof(RoomPlayer));
    }

    s->current_room_id = -1;

    if (room->summary.player_count <= 0) {
        remove_room_at(room_idx);
        return;
    }

    if (was_host) {
        /* Transfer host ownership to the next waiting player */
        strncpy(room->summary.host_username, room->players[0].username,
                sizeof(room->summary.host_username) - 1);
        room->summary.host_username[sizeof(room->summary.host_username) - 1] = '\0';

        char notice[128];
        snprintf(notice, sizeof(notice), "200|HOST_CHANGED|%d|%s",
                 room_id, room->summary.host_username);
        for (int i = 0; i < room->summary.player_count; i++) {
            ClientSession *peer = session_find_by_user(sessions, max_clients,
                                                       room->players[i].username);
            if (peer && peer->active) {
                send_line(peer->sockfd, notice);
            }
        }
    }
}

void room_on_disconnect_waiting(ClientSession *s, ClientSession sessions[], int max_clients) {
    if (!s || !s->is_logged_in || s->current_room_id == -1) return;

    int idx = find_room_index(s->current_room_id);
    if (idx < 0) {
        s->current_room_id = -1;
        return;
    }

    if (g_rooms[idx].summary.status == ROOM_WAITING) {
        remove_waiting_player(idx, s, sessions, max_clients);
    }
}

static void handle_create_room(ClientSession *s, const char *raw_line, const char *args) {
    if (s->current_room_id != -1) {
        send_line(s->sockfd, "403|ALREADY_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ALREADY_IN_ROOM");
        return;
    }

    char room_name[MAX_ROOM_NAME_LEN];
    char num_q_str[32];
    char dur_str[32];
    int num_q = 0;
    int duration_sec = 0;

    if (parse_three_args(args, room_name, sizeof(room_name),
                         num_q_str, sizeof(num_q_str),
                         dur_str, sizeof(dur_str)) < 0 ||
        !is_valid_room_name(room_name) ||
        parse_positive_int(num_q_str, &num_q) < 0 ||
        parse_positive_int(dur_str, &duration_sec) < 0 ||
        num_q > MAX_EXAM_QUESTIONS) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_PARAMS");
        return;
    }

    if (g_room_count >= MAX_ROOMS) {
        send_line(s->sockfd, "400|ROOM_LIMIT_REACHED");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "ROOM_LIMIT_REACHED");
        return;
    }

    ExamRoom *room = &g_rooms[g_room_count++];
    memset(room, 0, sizeof(ExamRoom));
    room->summary.room_id = g_next_room_id++;
    strncpy(room->summary.room_name, room_name, sizeof(room->summary.room_name) - 1);
    strncpy(room->summary.host_username, s->username, sizeof(room->summary.host_username) - 1);
    room->summary.num_questions = num_q;
    room->summary.duration_sec = duration_sec;
    room->summary.player_count = 1;
    room->summary.status = ROOM_WAITING;
    room->summary.start_time = 0;
    room->summary.end_time = 0;

    init_player_slot(&room->players[0], s->username);
    s->current_room_id = room->summary.room_id;

    char resp[128];
    char detail[64];
    snprintf(resp, sizeof(resp), "200|ROOM_CREATED|%d", room->summary.room_id);
    snprintf(detail, sizeof(detail), "ROOM_ID=%d", room->summary.room_id);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

static void handle_list_rooms(ClientSession *s, const char *raw_line) {
    char resp[MAX_LINE_LEN];
    int offset = snprintf(resp, sizeof(resp), "200|ROOM_LIST|%d|", g_room_count);
    if (offset < 0 || (size_t)offset >= sizeof(resp)) {
        send_line(s->sockfd, "400|INTERNAL_ERROR");
        return;
    }

    for (int i = 0; i < g_room_count; i++) {
        const RoomSummary *r = &g_rooms[i].summary;
        int written = snprintf(resp + offset, sizeof(resp) - (size_t)offset,
                               "%s%d~%s~%s~%d~%d~%d~%s",
                               (i > 0) ? ";" : "",
                               r->room_id,
                               r->room_name,
                               r->host_username,
                               r->num_questions,
                               r->duration_sec,
                               r->player_count,
                               room_status_to_str(r->status));
        if (written < 0 || (size_t)(offset + written) >= sizeof(resp)) {
            break;
        }
        offset += written;
    }

    char detail[64];
    snprintf(detail, sizeof(detail), "COUNT=%d", g_room_count);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

static void handle_join_room(ClientSession *s, const char *raw_line, const char *args) {
    int room_id = 0;
    if (parse_positive_int(args, &room_id) < 0) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_PARAMS");
        return;
    }

    if (s->current_room_id != -1) {
        send_line(s->sockfd, "403|ALREADY_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ALREADY_IN_ROOM");
        return;
    }

    ExamRoom *room = room_find_by_id(room_id);
    if (!room) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND, "ROOM_NOT_FOUND");
        return;
    }

    if (room->summary.status != ROOM_WAITING) {
        send_line(s->sockfd, "403|ROOM_NOT_WAITING");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ROOM_NOT_WAITING");
        return;
    }

    if (room->summary.player_count >= MAX_ROOM_PLAYERS) {
        send_line(s->sockfd, "403|ROOM_FULL");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ROOM_FULL");
        return;
    }

    if (room_find_player_index(room, s->username) >= 0) {
        send_line(s->sockfd, "403|ALREADY_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ALREADY_IN_ROOM");
        return;
    }

    init_player_slot(&room->players[room->summary.player_count], s->username);
    room->summary.player_count++;
    s->current_room_id = room_id;

    char resp[256];
    char detail[64];
    snprintf(resp, sizeof(resp), "200|JOINED_ROOM|%d|%s|%s|%d|%d",
             room->summary.room_id,
             room->summary.room_name,
             room->summary.host_username,
             room->summary.num_questions,
             room->summary.duration_sec);
    snprintf(detail, sizeof(detail), "JOINED_ROOM=%d", room_id);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

static void handle_leave_room(ClientSession *s, ClientSession sessions[], int max_clients,
                              const char *raw_line, const char *args) {
    int room_id = 0;
    if (parse_positive_int(args, &room_id) < 0) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_PARAMS");
        return;
    }

    int idx = find_room_index(room_id);
    if (idx < 0) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND, "ROOM_NOT_FOUND");
        return;
    }

    ExamRoom *room = &g_rooms[idx];
    if (s->current_room_id != room_id || room_find_player_index(room, s->username) < 0) {
        send_line(s->sockfd, "403|NOT_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "NOT_IN_ROOM");
        return;
    }

    if (room->summary.status == ROOM_ONGOING) {
        send_line(s->sockfd, "403|CANNOT_LEAVE_ONGOING");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "CANNOT_LEAVE_ONGOING");
        return;
    }

    if (room->summary.status != ROOM_WAITING) {
        send_line(s->sockfd, "403|ROOM_NOT_WAITING");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ROOM_NOT_WAITING");
        return;
    }

    remove_waiting_player(idx, s, sessions, max_clients);

    char resp[128];
    char detail[64];
    snprintf(resp, sizeof(resp), "200|LEFT_ROOM|%d", room_id);
    snprintf(detail, sizeof(detail), "LEFT_ROOM=%d", room_id);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

static void handle_view_results(ClientSession *s, const char *raw_line, const char *args) {
    int room_id = 0;
    if (parse_positive_int(args, &room_id) < 0) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "INVALID_PARAMS");
        return;
    }

    ExamRoom *room = room_find_by_id(room_id);
    if (!room) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND, "ROOM_NOT_FOUND");
        return;
    }

    if (room->summary.status != ROOM_FINISHED) {
        send_line(s->sockfd, "403|ROOM_NOT_FINISHED");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ROOM_NOT_FINISHED");
        return;
    }

    char resp[MAX_LINE_LEN];
    int offset = snprintf(resp, sizeof(resp), "200|ROOM_RESULTS|%d|%s|%d|",
                          room->summary.room_id,
                          room->summary.room_name,
                          room->summary.num_questions);
    if (offset < 0 || (size_t)offset >= sizeof(resp)) {
        send_line(s->sockfd, "400|INTERNAL_ERROR");
        return;
    }

    for (int i = 0; i < room->summary.player_count; i++) {
        const RoomPlayer *p = &room->players[i];
        int written = snprintf(resp + offset, sizeof(resp) - (size_t)offset,
                               "%s%s~%d~%s",
                               (i > 0) ? ";" : "",
                               p->username,
                               p->score,
                               submit_status_to_str(p->submit_status));
        if (written < 0 || (size_t)(offset + written) >= sizeof(resp)) {
            break;
        }
        offset += written;
    }

    char detail[64];
    snprintf(detail, sizeof(detail), "ROOM_RESULTS=%d", room_id);
    send_line(s->sockfd, resp);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

int room_handle_command(ClientSession *s, ClientSession sessions[], int max_clients,
                        const char *raw_line, const char *cmd, const char *args) {
    if (strcmp(cmd, CMD_CREATE_ROOM) == 0) {
        handle_create_room(s, raw_line, args);
        return 1;
    }
    if (strcmp(cmd, CMD_LIST_ROOMS) == 0) {
        handle_list_rooms(s, raw_line);
        return 1;
    }
    if (strcmp(cmd, CMD_JOIN_ROOM) == 0) {
        handle_join_room(s, raw_line, args);
        return 1;
    }
    if (strcmp(cmd, CMD_LEAVE_ROOM) == 0) {
        handle_leave_room(s, sessions, max_clients, raw_line, args);
        return 1;
    }
    if (strcmp(cmd, CMD_VIEW_RESULTS) == 0) {
        handle_view_results(s, raw_line, args);
        return 1;
    }
    return 0;
}
