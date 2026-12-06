#include "exam_handler.h"
#include "framing.h"
#include "logger.h"
#include "protocol.h"
#include "storage.h"

#include <stdio.h>

int exam_init(void) {
    /* TODO(Vinh): Load questions from data/questions.txt and history from data/rooms_history.txt */
    return 0;
}

void handle_exam_command(ClientSession *s, ClientSession sessions[], int max_clients,
                         const char *raw_line, const char *cmd, const char *args) {
    (void)sessions;
    (void)max_clients;
    (void)cmd;
    (void)args;

    /* TODO(Vinh): Dispatch practice & exam room commands here */
    send_line(s->sockfd, "400|NOT_IMPLEMENTED");
    logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST, "NOT_IMPLEMENTED");
}

void exam_tick_check(ClientSession sessions[], int max_clients, time_t now) {
    (void)sessions;
    (void)max_clients;
    (void)now;

    /* TODO(Vinh): Check all ONGOING rooms where now >= start_time + duration_sec */
}

void exam_on_disconnect(ClientSession *s, ClientSession sessions[], int max_clients) {
    (void)s;
    (void)sessions;
    (void)max_clients;

    /* TODO(Vinh): Remove disconnected user from WAITING room or preserve partial exam state */
}
