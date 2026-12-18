#include "exam_handler.h"
#include "framing.h"
#include "logger.h"
#include "protocol.h"
#include "room_manager.h"
#include "storage.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int exam_init(void) {
    /* Vinh (#12): Load finished rooms & results history from data/rooms_history.txt */
    if (room_manager_init() < 0) {
        return -1;
    }
    /* TODO(Tuan): Load questions from data/questions.txt via question_bank */
    return 0;
}

void handle_exam_command(ClientSession *s, ClientSession sessions[], int max_clients,
                         const char *raw_line, const char *cmd, const char *args) {
    /* Vinh (#5, #7, #8, #9, #12): CREATE_ROOM, LIST_ROOMS, JOIN_ROOM, LEAVE_ROOM, VIEW_RESULTS */
    if (room_handle_command(s, sessions, max_clients, raw_line, cmd, args)) {
        return;
    }

    /* Vinh (#5): Pre-check room existence, host permission & status for START_EXAM */
    if (strcmp(cmd, CMD_START_EXAM) == 0) {
        int room_id = (args && args[0] != '\0') ? atoi(args) : 0;
        ExamRoom *room = room_find_by_id(room_id);
        if (!room) {
            send_line(s->sockfd, "404|ROOM_NOT_FOUND");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND, "ROOM_NOT_FOUND");
            return;
        }
        if (!room_is_host(room, s->username)) {
            send_line(s->sockfd, "403|NOT_ROOM_HOST");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "NOT_ROOM_HOST");
            return;
        }
        if (room->summary.status != ROOM_WAITING) {
            send_line(s->sockfd, "403|ROOM_ALREADY_STARTED");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN, "ROOM_ALREADY_STARTED");
            return;
        }
        /* TODO(Tuan): Set ONGOING, shuffle questions via question_bank, broadcast 200|EXAM_STARTED (#10) */
    }

    /*
     * TODO(Tuan): START_PRACTICE, SUBMIT_PRACTICE, START_EXAM (broadcast), SAVE_ANS, SUBMIT_EXAM (#6, #10, #11)
     */
    send_line(s->sockfd, "400|NOT_IMPLEMENTED");
    logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "NOT_IMPLEMENTED");
}

void exam_tick_check(ClientSession sessions[], int max_clients, time_t now) {
    (void)sessions;
    (void)max_clients;
    (void)now;

    /* TODO(Tuan): Check all ONGOING rooms where now >= start_time + duration_sec (#11) */
}

void exam_on_disconnect(ClientSession *s, ClientSession sessions[], int max_clients) {
    /* Vinh (#9): Remove disconnected user from WAITING room */
    room_on_disconnect_waiting(s, sessions, max_clients);

    /* TODO(Tuan): Preserve partial exam state / auto-grade on timeout if ONGOING (#11) */
}
