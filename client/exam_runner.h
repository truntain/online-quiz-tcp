#ifndef EXAM_RUNNER_H
#define EXAM_RUNNER_H

#include "ui_menu.h"

/*
 * TODO(Tuan): Implement interactive exam & practice screens with select() countdown timer.
 * - `questions_payload` is the raw `<ds_cau_hoi>` string from Server:
 *   q_id~text~optA~optB~optC~optD;...
 */
void run_practice_ui(ClientContext *ctx, int practice_id, int duration_sec,
                     int num_questions, const char *questions_payload);

void run_exam_ui(ClientContext *ctx, int room_id, int duration_sec,
                 int num_questions, const char *questions_payload);

#endif /* EXAM_RUNNER_H */
