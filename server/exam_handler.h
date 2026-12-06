#ifndef EXAM_HANDLER_H
#define EXAM_HANDLER_H

#include <time.h>
#include "session.h"

/* Initialize question bank, room list, and load finished rooms history on startup */
int  exam_init(void);

/*
 * Handle authenticated exam & practice commands:
 * START_PRACTICE, SUBMIT_PRACTICE, CREATE_ROOM, LIST_ROOMS,
 * JOIN_ROOM, LEAVE_ROOM, START_EXAM, SAVE_ANS, SUBMIT_EXAM, VIEW_RESULTS.
 */
void handle_exam_command(ClientSession *s, ClientSession sessions[], int max_clients,
                         const char *raw_line, const char *cmd, const char *args);

/* Called every ~1 second by server main loop to auto-finish expired exams */
void exam_tick_check(ClientSession sessions[], int max_clients, time_t now);

/* Called when a logged-in client logs out or disconnects abruptly */
void exam_on_disconnect(ClientSession *s, ClientSession sessions[], int max_clients);

#endif /* EXAM_HANDLER_H */
