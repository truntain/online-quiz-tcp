#include "exam_runner.h"
#include "net_client.h"

#include <stdio.h>

void run_practice_ui(ClientContext *ctx, int practice_id, int duration_sec,
                     int num_questions, const char *questions_payload) {
    (void)ctx;
    (void)practice_id;
    (void)duration_sec;
    (void)num_questions;
    (void)questions_payload;
    /* TODO(Tuan): Parse questions, run countdown with select(STDIN, sockfd), send SUBMIT_PRACTICE */
    printf("[EXAM_RUNNER] Practice UI not implemented yet (TODO: Tuan)\n");
}

void run_exam_ui(ClientContext *ctx, int room_id, int duration_sec,
                 int num_questions, const char *questions_payload) {
    (void)ctx;
    (void)room_id;
    (void)duration_sec;
    (void)num_questions;
    (void)questions_payload;
    /* TODO(Tuan): Parse questions, run countdown with select(STDIN, sockfd), send SUBMIT_EXAM */
    printf("[EXAM_RUNNER] Exam UI not implemented yet (TODO: Tuan)\n");
}
