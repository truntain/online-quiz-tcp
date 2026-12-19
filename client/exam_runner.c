#include "exam_runner.h"
#include "framing.h"
#include "net_client.h"
#include "protocol.h"
#include "types.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

static void copy_slice(char *dst, size_t dst_size, const char *src, size_t len) {
    if (!dst || dst_size == 0) return;
    if (len >= dst_size) {
        len = dst_size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

/* Parse `<ds_cau_hoi>` ("id~text~A~B~C~D;...") into questions[]. Returns parsed count. */
static int parse_questions_payload(const char *payload, Question questions[], int max_q) {
    if (!payload || payload[0] == '\0' || !questions || max_q <= 0) {
        return 0;
    }

    int count = 0;
    const char *p = payload;

    while (*p != '\0' && count < max_q) {
        const char *semi = strchr(p, DELIM_ITEM);
        size_t item_len = semi ? (size_t)(semi - p) : strlen(p);

        if (item_len > 0) {
            const char *f_start[6];
            size_t      f_len[6];
            const char *cur = p;
            const char *end = p + item_len;
            int ok = 1;

            for (int i = 0; i < 5; i++) {
                const char *tilde = (const char *)memchr(cur, DELIM_SUBFIELD, (size_t)(end - cur));
                if (!tilde) {
                    ok = 0;
                    break;
                }
                f_start[i] = cur;
                f_len[i] = (size_t)(tilde - cur);
                cur = tilde + 1;
            }

            if (ok) {
                f_start[5] = cur;
                f_len[5] = (size_t)(end - cur);

                char id_buf[32];
                copy_slice(id_buf, sizeof(id_buf), f_start[0], f_len[0]);
                int qid = atoi(id_buf);
                if (qid > 0) {
                    Question *q = &questions[count];
                    memset(q, 0, sizeof(*q));
                    q->id = qid;
                    copy_slice(q->text,  sizeof(q->text),  f_start[1], f_len[1]);
                    copy_slice(q->opt_a, sizeof(q->opt_a), f_start[2], f_len[2]);
                    copy_slice(q->opt_b, sizeof(q->opt_b), f_start[3], f_len[3]);
                    copy_slice(q->opt_c, sizeof(q->opt_c), f_start[4], f_len[4]);
                    copy_slice(q->opt_d, sizeof(q->opt_d), f_start[5], f_len[5]);
                    count++;
                }
            }
        }

        if (!semi) break;
        p = semi + 1;
    }

    return count;
}

static int count_answered(const char answers[], int n) {
    int c = 0;
    for (int i = 0; i < n; i++) {
        if (answers[i] != 'N') c++;
    }
    return c;
}

static void build_answers_string(const Question questions[], const char answers[],
                                 int n, char *out, size_t out_size) {
    size_t pos = 0;
    out[0] = '\0';
    for (int i = 0; i < n; i++) {
        int w = snprintf(out + pos, out_size - pos, "%s%d:%c",
                         (i == 0 ? "" : ","), questions[i].id, answers[i]);
        if (w < 0 || (size_t)w >= out_size - pos) {
            break;
        }
        pos += (size_t)w;
    }
}

static void print_question_screen(int is_exam, int session_id,
                                  const Question questions[], const char answers[],
                                  int total, int cur, long remaining_sec) {
    if (remaining_sec < 0) remaining_sec = 0;
    long mins = remaining_sec / 60;
    long secs = remaining_sec % 60;

    printf("\n==========================================================\n");
    if (is_exam) {
        printf("  PHONG THI #%d  |  Con lai: %02ld:%02ld  |  Da lam: %d/%d\n",
               session_id, mins, secs, count_answered(answers, total), total);
    } else {
        printf("  LUYEN TAP #%d  |  Con lai: %02ld:%02ld  |  Da lam: %d/%d\n",
               session_id, mins, secs, count_answered(answers, total), total);
    }
    printf("==========================================================\n");
    printf("Cau %d/%d (ID=%d): %s\n", cur + 1, total, questions[cur].id, questions[cur].text);
    printf("  A. %s\n", questions[cur].opt_a);
    printf("  B. %s\n", questions[cur].opt_b);
    printf("  C. %s\n", questions[cur].opt_c);
    printf("  D. %s\n", questions[cur].opt_d);
    printf("-> Dap an hien tai: %s\n",
           answers[cur] == 'N' ? "(chua chon)" : (char[]){answers[cur], '\0'});
    printf("----------------------------------------------------------\n");
    printf("[A/B/C/D] Chon dap an | [n] Cau sau | [p] Cau truoc | [1-%d] Nhay cau\n", total);
    printf("[t] Xem thoi gian & tong quan | [s] Nop bai som\n");
    printf("Nhap lua chon: ");
    fflush(stdout);
}

static void print_summary_status(const char answers[], int total, long remaining_sec) {
    if (remaining_sec < 0) remaining_sec = 0;
    printf("\n--- Thoi gian con lai: %02ld:%02ld | Da lam: %d/%d ---\n",
           remaining_sec / 60, remaining_sec % 60, count_answered(answers, total), total);
    for (int i = 0; i < total; i++) {
        printf("[%d:%c]%s", i + 1, answers[i] == 'N' ? '-' : answers[i],
               ((i + 1) % 10 == 0 || i == total - 1) ? "\n" : " ");
    }
    printf("Nhap lua chon: ");
    fflush(stdout);
}

static void send_submit_command(ClientContext *ctx, int is_exam, int session_id,
                                const Question questions[], const char answers[], int total) {
    char ans_buf[MAX_LINE_LEN - 64];
    build_answers_string(questions, answers, total, ans_buf, sizeof(ans_buf));

    char cmd[MAX_LINE_LEN];
    if (is_exam) {
        snprintf(cmd, sizeof(cmd), "%s|%d|%s", CMD_SUBMIT_EXAM, session_id, ans_buf);
    } else {
        snprintf(cmd, sizeof(cmd), "%s|%d|%s", CMD_SUBMIT_PRACTICE, session_id, ans_buf);
    }
    net_send_cmd(ctx->sockfd, cmd);
}

/*
 * Process one server line during an active quiz session.
 * Returns 1 if the quiz session should terminate, 0 to continue.
 */
static int handle_server_line(ClientContext *ctx, int is_exam, const char *line) {
    if (!line || line[0] == '\0') return 0;

    if (strncmp(line, "200|SAVE_ANS_OK|", 16) == 0) {
        return 0; /* Silent ACK for per-question autosave */
    }

    if (!is_exam && strncmp(line, "200|PRACTICE_RESULT|", 20) == 0) {
        int correct = 0, total = 0;
        if (sscanf(line + 20, "%d|%d", &correct, &total) == 2) {
            printf("\n==========================================================\n");
            printf("  KET QUA LUYEN TAP: Ban tra loi dung %d / %d cau!\n", correct, total);
            printf("==========================================================\n");
        } else {
            printf("\n[SERVER] %s\n", line);
        }
        return 1;
    }

    if (is_exam && strncmp(line, "200|SUBMIT_ACK|", 15) == 0) {
        int rid = 0, correct = 0, total = 0;
        if (sscanf(line + 15, "%d|%d|%d", &rid, &correct, &total) == 3) {
            printf("\n==========================================================\n");
            printf("  NOP BAI SOM THANH CONG (Phong #%d): Dung %d / %d cau!\n",
                   rid, correct, total);
            printf("==========================================================\n");
        } else {
            printf("\n[SERVER] %s\n", line);
        }
        return 1;
    }

    if (is_exam && strncmp(line, "200|EXAM_ENDED|", 15) == 0) {
        int rid = 0, correct = 0, total = 0;
        if (sscanf(line + 15, "%d|%d|%d", &rid, &correct, &total) == 3) {
            printf("\n==========================================================\n");
            printf("  HET GIO THI (Phong #%d)! Ket qua chot: Dung %d / %d cau!\n",
                   rid, correct, total);
            printf("==========================================================\n");
        } else {
            printf("\n[SERVER] %s\n", line);
        }
        ctx->current_room_id = -1;
        return 1;
    }

    printf("\n[SERVER] %s\n", line);
    if (strncmp(line, "403|", 4) == 0 || strncmp(line, "404|", 4) == 0) {
        return 1;
    }
    return 0;
}

static void run_quiz_loop(ClientContext *ctx, int is_exam, int session_id,
                          int duration_sec, int num_questions,
                          const char *questions_payload) {
    if (!ctx || ctx->sockfd < 0) return;

    Question questions[MAX_EXAM_QUESTIONS];
    int total = parse_questions_payload(questions_payload, questions, MAX_EXAM_QUESTIONS);
    if (total <= 0) {
        printf("[LOI] Khong phan tich duoc de thi tu Server.\n");
        return;
    }
    if (num_questions > 0 && num_questions < total) {
        total = num_questions;
    }

    char answers[MAX_EXAM_QUESTIONS];
    for (int i = 0; i < total; i++) {
        answers[i] = 'N';
    }

    int cur = 0;
    int submitted = 0;
    time_t deadline = time(NULL) + (duration_sec > 0 ? duration_sec : 60);
    time_t wait_after_submit = 0;

    print_question_screen(is_exam, session_id, questions, answers, total, cur,
                          (long)(deadline - time(NULL)));

    while (1) {
        /* 1. Drain any already-buffered server lines first */
        char sline[MAX_LINE_LEN];
        while (lb_pop_line(&ctx->lb, sline, sizeof(sline))) {
            if (handle_server_line(ctx, is_exam, sline)) {
                return;
            }
        }

        time_t now = time(NULL);
        long remaining = (long)(deadline - now);

        /* 2. Handle countdown reaching 0 */
        if (!submitted && remaining <= 0) {
            if (is_exam) {
                /*
                 * In Exam Mode, every answer is already persisted via SAVE_ANS and
                 * Server's 1Hz exam_tick_check() is authoritative for timeout grading.
                 * Do NOT send a racing SUBMIT_EXAM here, otherwise Server may reply
                 * with an extra 403|ROOM_NOT_ONGOING after 200|EXAM_ENDED and desync
                 * subsequent menu responses.
                 */
                printf("\n\n[HET GIO] Dang cho Server chot ket qua...\n");
                fflush(stdout);
            } else {
                printf("\n\n[HET GIO] Dang tu dong nop bai len Server...\n");
                fflush(stdout);
                send_submit_command(ctx, is_exam, session_id, questions, answers, total);
            }
            submitted = 1;
            wait_after_submit = now + 5;
        }

        if (submitted && wait_after_submit > 0 && now >= wait_after_submit) {
            printf("[CANH BAO] Khong nhan duoc phan hoi ket qua tu Server.\n");
            return;
        }

        /* 3. Multiplex STDIN and server socket with 1-second timeout */
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(ctx->sockfd, &readfds);
        int max_fd = ctx->sockfd;

        if (!submitted) {
            FD_SET(STDIN_FILENO, &readfds);
            if (STDIN_FILENO > max_fd) {
                max_fd = STDIN_FILENO;
            }
        }

        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int ready = select(max_fd + 1, &readfds, NULL, NULL, &tv);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select");
            return;
        }

        /* 4. Handle async messages from Server (EXAM_ENDED, SUBMIT_ACK, PRACTICE_RESULT) */
        if (ready > 0 && FD_ISSET(ctx->sockfd, &readfds)) {
            int n = lb_recv_data(ctx->sockfd, &ctx->lb);
            if (n <= 0) {
                printf("\n[MAT KET NOI] Server da ngat ket noi.\n");
                return;
            }
            while (lb_pop_line(&ctx->lb, sline, sizeof(sline))) {
                if (handle_server_line(ctx, is_exam, sline)) {
                    return;
                }
            }
        }

        /* 5. Handle user keyboard input */
        if (!submitted && ready > 0 && FD_ISSET(STDIN_FILENO, &readfds)) {
            char input[64];
            if (!fgets(input, sizeof(input), stdin)) {
                /* EOF on stdin: auto-submit safely */
                send_submit_command(ctx, is_exam, session_id, questions, answers, total);
                submitted = 1;
                wait_after_submit = time(NULL) + 5;
                continue;
            }

            /* Trim leading/trailing whitespace */
            input[strcspn(input, "\r\n")] = '\0';
            char *cmd = input;
            while (*cmd == ' ' || *cmd == '\t') cmd++;

            if (cmd[0] == '\0') {
                printf("Nhap lua chon: ");
                fflush(stdout);
                continue;
            }

            remaining = (long)(deadline - time(NULL));

            /* Single-letter commands */
            if (cmd[1] == '\0') {
                char c = (char)toupper((unsigned char)cmd[0]);
                if (c == 'A' || c == 'B' || c == 'C' || c == 'D') {
                    answers[cur] = c;
                    if (is_exam) {
                        char save_cmd[64];
                        snprintf(save_cmd, sizeof(save_cmd), "%s|%d|%d:%c",
                                 CMD_SAVE_ANS, session_id, questions[cur].id, c);
                        net_send_cmd(ctx->sockfd, save_cmd);
                    }
                    if (cur + 1 < total) {
                        cur++;
                    }
                    print_question_screen(is_exam, session_id, questions, answers,
                                          total, cur, remaining);
                    continue;
                }
                if (c == 'N') {
                    if (cur + 1 < total) cur++;
                    print_question_screen(is_exam, session_id, questions, answers,
                                          total, cur, remaining);
                    continue;
                }
                if (c == 'P') {
                    if (cur > 0) cur--;
                    print_question_screen(is_exam, session_id, questions, answers,
                                          total, cur, remaining);
                    continue;
                }
                if (c == 'T') {
                    print_summary_status(answers, total, remaining);
                    continue;
                }
                if (c == 'S') {
                    printf("\n[NOP BAI] Dang gui bai lam len Server...\n");
                    fflush(stdout);
                    send_submit_command(ctx, is_exam, session_id, questions, answers, total);
                    submitted = 1;
                    wait_after_submit = time(NULL) + 5;
                    continue;
                }
            }

            /* Numeric jump to question 1..total */
            char *endptr = NULL;
            long target = strtol(cmd, &endptr, 10);
            if (*endptr == '\0' && target >= 1 && target <= total) {
                cur = (int)(target - 1);
                print_question_screen(is_exam, session_id, questions, answers,
                                      total, cur, remaining);
                continue;
            }

            printf("Lenh khong hop le! Nhap A/B/C/D, n, p, t, s, hoac so 1-%d: ", total);
            fflush(stdout);
        }
    }
}

void run_practice_ui(ClientContext *ctx, int practice_id, int duration_sec,
                     int num_questions, const char *questions_payload) {
    run_quiz_loop(ctx, 0, practice_id, duration_sec, num_questions, questions_payload);
}

void run_exam_ui(ClientContext *ctx, int room_id, int duration_sec,
                 int num_questions, const char *questions_payload) {
    run_quiz_loop(ctx, 1, room_id, duration_sec, num_questions, questions_payload);
}
