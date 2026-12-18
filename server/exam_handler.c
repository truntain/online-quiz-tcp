#include "exam_handler.h"
#include "framing.h"
#include "logger.h"
#include "protocol.h"
#include "storage.h"

#include <stdio.h>

int exam_init(void) {
    /* TODO(Tuan): Load questions from data/questions.txt via storage_load_questions() */
    /* TODO(Vinh): Load history from data/rooms_history.txt via storage_load_room_history() */
    return 0;
}

void handle_exam_command(ClientSession *s, ClientSession sessions[], int max_clients,
                         const char *raw_line, const char *cmd, const char *args) {
    (void)sessions;
    (void)max_clients;
    (void)cmd;
    (void)args;

    /*
     * TODO(Vinh): CREATE_ROOM, LIST_ROOMS, JOIN_ROOM, LEAVE_ROOM, VIEW_RESULTS + quyen 403 (#5, #7, #8, #9, #12)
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
    (void)s;
    (void)sessions;
    (void)max_clients;

    /* TODO(Vinh): Remove disconnected user from WAITING room (#9) */
    /* TODO(Tuan): Preserve partial exam state / auto-grade on timeout if ONGOING (#11) */
}
