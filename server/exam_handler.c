#include "exam_handler.h"
#include "framing.h"
#include "logger.h"
#include "protocol.h"
#include "question_bank.h"
#include "room_manager.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int    active;
    int    practice_id;
    char   username[MAX_USERNAME_LEN];
    int    num_questions;
    int    duration_sec;
    int    question_ids[MAX_EXAM_QUESTIONS];
    time_t start_time;
} PracticeSession;

static PracticeSession g_practices[MAX_CLIENTS];
static int             g_next_practice_id = 1;

static int parse_positive_int(const char *str, int *out_val) {
    if (!str || str[0] == '\0' || !out_val) {
        return 0;
    }
    char *endptr = NULL;
    long v = strtol(str, &endptr, 10);
    if (*endptr != '\0' || v <= 0 || v > 1000000) {
        return 0;
    }
    *out_val = (int)v;
    return 1;
}

static void clear_user_practice(const char *username) {
    if (!username || username[0] == '\0') {
        return;
    }
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_practices[i].active &&
            strcmp(g_practices[i].username, username) == 0) {
            memset(&g_practices[i], 0, sizeof(g_practices[i]));
        }
    }
}

static PracticeSession *alloc_practice_slot(const char *username) {
    clear_user_practice(username);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (!g_practices[i].active) {
            return &g_practices[i];
        }
    }
    return NULL;
}

static PracticeSession *find_practice(int practice_id, const char *username) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_practices[i].active && g_practices[i].practice_id == practice_id &&
            strcmp(g_practices[i].username, username) == 0) {
            return &g_practices[i];
        }
    }
    return NULL;
}

/* Muc #6: START_PRACTICE|<num_q>|<duration_sec> */
static void handle_start_practice(ClientSession *s, const char *raw_line,
                                  const char *args) {
    const char *bar = strchr(args, DELIM_FIELD);
    if (!bar || strchr(bar + 1, DELIM_FIELD) != NULL) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_PARAMS");
        return;
    }

    char num_str[32];
    size_t num_len = (size_t)(bar - args);
    if (num_len == 0 || num_len >= sizeof(num_str)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_PARAMS");
        return;
    }
    memcpy(num_str, args, num_len);
    num_str[num_len] = '\0';

    int num_q = 0;
    int duration_sec = 0;
    if (!parse_positive_int(num_str, &num_q)) {
        send_line(s->sockfd, "400|INVALID_QUESTION_COUNT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_QUESTION_COUNT");
        return;
    }
    if (!parse_positive_int(bar + 1, &duration_sec)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_DURATION");
        return;
    }

    int total_avail = qb_count();
    if (num_q > total_avail || num_q > MAX_EXAM_QUESTIONS) {
        send_line(s->sockfd, "400|INVALID_QUESTION_COUNT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_QUESTION_COUNT");
        return;
    }

    int picked[MAX_EXAM_QUESTIONS];
    if (qb_pick_random(num_q, picked) != num_q) {
        send_line(s->sockfd, "400|INVALID_QUESTION_COUNT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PICK_QUESTIONS_FAILED");
        return;
    }

    char q_payload[MAX_LINE_LEN - 128];
    if (qb_format_questions(picked, num_q, q_payload, sizeof(q_payload)) < 0) {
        send_line(s->sockfd, "400|PAYLOAD_TOO_LARGE");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PAYLOAD_TOO_LARGE");
        return;
    }

    PracticeSession *ps = alloc_practice_slot(s->username);
    if (!ps) {
        send_line(s->sockfd, "400|SERVER_BUSY");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "NO_PRACTICE_SLOT");
        return;
    }

    ps->active = 1;
    ps->practice_id = g_next_practice_id++;
    snprintf(ps->username, sizeof(ps->username), "%s", s->username);
    ps->num_questions = num_q;
    ps->duration_sec = duration_sec;
    ps->start_time = time(NULL);
    for (int i = 0; i < num_q; i++) {
        const Question *q = qb_get_at(picked[i]);
        ps->question_ids[i] = q ? q->id : 0;
    }
    s->active_practice_id = ps->practice_id;

    char resp[MAX_LINE_LEN];
    int n = snprintf(resp, sizeof(resp), "200|PRACTICE_STARTED|%d|%d|%d|%s",
                     ps->practice_id, duration_sec, num_q, q_payload);
    if (n < 0 || (size_t)n >= sizeof(resp)) {
        clear_user_practice(s->username);
        s->active_practice_id = -1;
        send_line(s->sockfd, "400|PAYLOAD_TOO_LARGE");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PAYLOAD_TOO_LARGE");
        return;
    }

    send_line(s->sockfd, resp);

    char detail[64];
    snprintf(detail, sizeof(detail), "PRACTICE_ID=%d,Q=%d,DUR=%d",
             ps->practice_id, num_q, duration_sec);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

/* Muc #6: SUBMIT_PRACTICE|<practice_id>|<q1:A,q2:C,...> */
static void handle_submit_practice(ClientSession *s, const char *raw_line,
                                   const char *args) {
    char id_str[32];
    const char *answers_str = "";
    const char *bar = strchr(args, DELIM_FIELD);

    if (bar) {
        size_t id_len = (size_t)(bar - args);
        if (id_len == 0 || id_len >= sizeof(id_str)) {
            send_line(s->sockfd, "400|INVALID_PARAMS");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                       "INVALID_PARAMS");
            return;
        }
        memcpy(id_str, args, id_len);
        id_str[id_len] = '\0';
        answers_str = bar + 1;
    } else {
        if (args[0] == '\0' || strlen(args) >= sizeof(id_str)) {
            send_line(s->sockfd, "400|INVALID_PARAMS");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                       "INVALID_PARAMS");
            return;
        }
        strcpy(id_str, args);
    }

    int practice_id = 0;
    if (!parse_positive_int(id_str, &practice_id)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_PRACTICE_ID");
        return;
    }

    PracticeSession *ps = find_practice(practice_id, s->username);
    if (!ps) {
        send_line(s->sockfd, "404|PRACTICE_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND,
                   "PRACTICE_NOT_FOUND");
        return;
    }

    int total = ps->num_questions;
    int correct = qb_grade_answers(ps->question_ids, total, answers_str);

    memset(ps, 0, sizeof(*ps));
    s->active_practice_id = -1;

    char resp[128];
    snprintf(resp, sizeof(resp), "200|PRACTICE_RESULT|%d|%d", correct, total);
    send_line(s->sockfd, resp);

    char detail[64];
    snprintf(detail, sizeof(detail), "PRACTICE_ID=%d,SCORE=%d/%d", practice_id,
             correct, total);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

/* Muc #10: START_EXAM|<room_id> (Host only -> ONGOING + broadcast questions) */
static void handle_start_exam(ClientSession *s, ClientSession sessions[],
                              int max_clients, const char *raw_line,
                              const char *args) {
    int room_id = 0;
    if (!parse_positive_int(args, &room_id)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_ROOM_ID");
        return;
    }

    ExamRoom *room = room_find_by_id(room_id);
    if (!room) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND,
                   "ROOM_NOT_FOUND");
        return;
    }

    if (!room_is_host(room, s->username)) {
        send_line(s->sockfd, "403|NOT_ROOM_HOST");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "NOT_ROOM_HOST");
        return;
    }

    if (room->summary.status != ROOM_WAITING) {
        send_line(s->sockfd, "403|ROOM_ALREADY_STARTED");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "ROOM_ALREADY_STARTED");
        return;
    }

    int num_q = room->summary.num_questions;
    int picked[MAX_EXAM_QUESTIONS];
    if (qb_pick_random(num_q, picked) != num_q) {
        send_line(s->sockfd, "400|INVALID_QUESTION_COUNT");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PICK_QUESTIONS_FAILED");
        return;
    }

    char q_payload[MAX_LINE_LEN - 128];
    if (qb_format_questions(picked, num_q, q_payload, sizeof(q_payload)) < 0) {
        send_line(s->sockfd, "400|PAYLOAD_TOO_LARGE");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PAYLOAD_TOO_LARGE");
        return;
    }

    char msg[MAX_LINE_LEN];
    int msg_len = snprintf(msg, sizeof(msg), "200|EXAM_STARTED|%d|%d|%d|%s",
                           room->summary.room_id, room->summary.duration_sec,
                           num_q, q_payload);
    if (msg_len < 0 || (size_t)msg_len >= sizeof(msg)) {
        send_line(s->sockfd, "400|PAYLOAD_TOO_LARGE");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "PAYLOAD_TOO_LARGE");
        return;
    }

    /* Transition room to ONGOING and initialize exam state */
    room->summary.status = ROOM_ONGOING;
    room->summary.start_time = time(NULL);
    room->summary.end_time = 0;
    for (int i = 0; i < num_q; i++) {
        const Question *q = qb_get_at(picked[i]);
        room->question_ids[i] = q ? q->id : 0;
    }

    int sent_count = 0;
    for (int i = 0; i < room->summary.player_count; i++) {
        room->players[i].submitted = 0;
        room->players[i].score = 0;
        room->players[i].submit_status = SUBMIT_NONE;
        memset(room->players[i].answers, 'N', sizeof(room->players[i].answers));

        ClientSession *target =
            session_find_by_user(sessions, max_clients, room->players[i].username);
        if (target && target->active) {
            if (send_line(target->sockfd, msg) == 0) {
                sent_count++;
            }
        }
    }

    char detail[96];
    snprintf(detail, sizeof(detail), "ROOM_ID=%d,BROADCAST=%d/%d,Q=%d,DUR=%d",
             room->summary.room_id, sent_count, room->summary.player_count,
             num_q, room->summary.duration_sec);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

static int apply_answer_to_player(const ExamRoom *room, RoomPlayer *p, int q_id,
                                  char ans) {
    if (!room || !p) {
        return 0;
    }
    char up = (char)toupper((unsigned char)ans);
    if (up != 'A' && up != 'B' && up != 'C' && up != 'D' && up != 'N') {
        return 0;
    }
    for (int i = 0; i < room->summary.num_questions; i++) {
        if (room->question_ids[i] == q_id) {
            p->answers[i] = up;
            return 1;
        }
    }
    return 0;
}

static void apply_answer_list_to_player(const ExamRoom *room, RoomPlayer *p,
                                        const char *answers_str) {
    if (!room || !p || !answers_str || answers_str[0] == '\0') {
        return;
    }

    const char *cur = answers_str;
    while (*cur != '\0') {
        const char *comma = strchr(cur, DELIM_PAIR_SEP);
        size_t tok_len = comma ? (size_t)(comma - cur) : strlen(cur);

        if (tok_len > 0 && tok_len < 32) {
            char tok[32];
            memcpy(tok, cur, tok_len);
            tok[tok_len] = '\0';

            char *colon = strchr(tok, DELIM_PAIR_KV);
            if (colon && colon[1] != '\0' && colon[2] == '\0') {
                *colon = '\0';
                int qid = 0;
                if (parse_positive_int(tok, &qid)) {
                    apply_answer_to_player(room, p, qid, colon[1]);
                }
            }
        }

        if (!comma) {
            break;
        }
        cur = comma + 1;
    }
}

static int grade_player_saved(const ExamRoom *room, const RoomPlayer *p) {
    if (!room || !p) {
        return 0;
    }
    int correct = 0;
    for (int i = 0; i < room->summary.num_questions; i++) {
        char ans = p->answers[i];
        if (ans != 'A' && ans != 'B' && ans != 'C' && ans != 'D') {
            continue;
        }
        const Question *q = qb_find_by_id(room->question_ids[i]);
        if (q && q->correct_ans == ans) {
            correct++;
        }
    }
    return correct;
}

/* Muc #11: SAVE_ANS|<room_id>|<q_id>:<ans> */
static void handle_save_ans(ClientSession *s, const char *raw_line,
                            const char *args) {
    const char *bar = strchr(args, DELIM_FIELD);
    if (!bar) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_PARAMS");
        return;
    }

    char id_str[32];
    size_t id_len = (size_t)(bar - args);
    if (id_len == 0 || id_len >= sizeof(id_str)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_ROOM_ID");
        return;
    }
    memcpy(id_str, args, id_len);
    id_str[id_len] = '\0';

    int room_id = 0;
    if (!parse_positive_int(id_str, &room_id)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_ROOM_ID");
        return;
    }

    ExamRoom *room = room_find_by_id(room_id);
    if (!room) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND,
                   "ROOM_NOT_FOUND");
        return;
    }
    if (room->summary.status != ROOM_ONGOING) {
        send_line(s->sockfd, "403|ROOM_NOT_ONGOING");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "ROOM_NOT_ONGOING");
        return;
    }

    int pidx = room_find_player_index(room, s->username);
    if (pidx < 0) {
        send_line(s->sockfd, "403|NOT_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "NOT_IN_ROOM");
        return;
    }
    RoomPlayer *player = &room->players[pidx];
    if (player->submitted) {
        send_line(s->sockfd, "403|ALREADY_SUBMITTED");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "ALREADY_SUBMITTED");
        return;
    }

    const char *pair = bar + 1;
    const char *colon = strchr(pair, DELIM_PAIR_KV);
    if (!colon || colon[1] == '\0' || colon[2] != '\0') {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_ANSWER_PAIR");
        return;
    }

    char qid_str[32];
    size_t qid_len = (size_t)(colon - pair);
    if (qid_len == 0 || qid_len >= sizeof(qid_str)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_QID");
        return;
    }
    memcpy(qid_str, pair, qid_len);
    qid_str[qid_len] = '\0';

    int q_id = 0;
    char ans = (char)toupper((unsigned char)colon[1]);
    if (!parse_positive_int(qid_str, &q_id) ||
        !apply_answer_to_player(room, player, q_id, ans)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_QUESTION_OR_ANS");
        return;
    }

    char resp[64];
    snprintf(resp, sizeof(resp), "200|SAVE_ANS_OK|%d|%d|%c", room_id, q_id, ans);
    send_line(s->sockfd, resp);

    char detail[64];
    snprintf(detail, sizeof(detail), "ROOM_ID=%d,Q=%d,ANS=%c", room_id, q_id,
             ans);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

/* Muc #11: SUBMIT_EXAM|<room_id>|<q1:A,q2:C,...> (Early submission) */
static void handle_submit_exam(ClientSession *s, const char *raw_line,
                               const char *args) {
    char id_str[32];
    const char *answers_str = "";
    const char *bar = strchr(args, DELIM_FIELD);

    if (bar) {
        size_t id_len = (size_t)(bar - args);
        if (id_len == 0 || id_len >= sizeof(id_str)) {
            send_line(s->sockfd, "400|INVALID_PARAMS");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                       "INVALID_ROOM_ID");
            return;
        }
        memcpy(id_str, args, id_len);
        id_str[id_len] = '\0';
        answers_str = bar + 1;
    } else {
        if (args[0] == '\0' || strlen(args) >= sizeof(id_str)) {
            send_line(s->sockfd, "400|INVALID_PARAMS");
            logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                       "INVALID_ROOM_ID");
            return;
        }
        strcpy(id_str, args);
    }

    int room_id = 0;
    if (!parse_positive_int(id_str, &room_id)) {
        send_line(s->sockfd, "400|INVALID_PARAMS");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
                   "INVALID_ROOM_ID");
        return;
    }

    ExamRoom *room = room_find_by_id(room_id);
    if (!room) {
        send_line(s->sockfd, "404|ROOM_NOT_FOUND");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_NOT_FOUND,
                   "ROOM_NOT_FOUND");
        return;
    }
    if (room->summary.status != ROOM_ONGOING) {
        send_line(s->sockfd, "403|ROOM_NOT_ONGOING");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "ROOM_NOT_ONGOING");
        return;
    }

    int pidx = room_find_player_index(room, s->username);
    if (pidx < 0) {
        send_line(s->sockfd, "403|NOT_IN_ROOM");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "NOT_IN_ROOM");
        return;
    }
    RoomPlayer *player = &room->players[pidx];
    if (player->submitted) {
        send_line(s->sockfd, "403|ALREADY_SUBMITTED");
        logger_log(s->ip, s->port, s->username, raw_line, CODE_FORBIDDEN,
                   "ALREADY_SUBMITTED");
        return;
    }

    apply_answer_list_to_player(room, player, answers_str);
    int correct = grade_player_saved(room, player);

    player->score = correct;
    player->submitted = 1;
    player->submit_status = SUBMIT_EARLY;

    char resp[128];
    snprintf(resp, sizeof(resp), "200|SUBMIT_ACK|%d|%d|%d", room_id, correct,
             room->summary.num_questions);
    send_line(s->sockfd, resp);

    char detail[96];
    snprintf(detail, sizeof(detail), "ROOM_ID=%d,EARLY,SCORE=%d/%d", room_id,
             correct, room->summary.num_questions);
    logger_log(s->ip, s->port, s->username, raw_line, CODE_OK, detail);
}

int exam_init(void) {
    memset(g_practices, 0, sizeof(g_practices));
    g_next_practice_id = 1;

    /* Vinh (#12): Load finished rooms & results history from data/rooms_history.txt */
    if (room_manager_init() < 0) {
        return -1;
    }

    /* Tuan (#6, #10): Load question bank from data/questions.txt */
    if (qb_init() < 0) {
        return -1;
    }

    return 0;
}

void handle_exam_command(ClientSession *s, ClientSession sessions[],
                         int max_clients, const char *raw_line, const char *cmd,
                         const char *args) {
    /* Vinh (#5, #7, #8, #9, #12): CREATE_ROOM, LIST_ROOMS, JOIN_ROOM, LEAVE_ROOM, VIEW_RESULTS */
    if (room_handle_command(s, sessions, max_clients, raw_line, cmd, args)) {
        return;
    }

    /* Tuan (#6, #10, #11): Practice, Start Exam (broadcast), Save Ans, Submit Exam */
    if (strcmp(cmd, CMD_START_PRACTICE) == 0) {
        handle_start_practice(s, raw_line, args);
        return;
    }
    if (strcmp(cmd, CMD_SUBMIT_PRACTICE) == 0) {
        handle_submit_practice(s, raw_line, args);
        return;
    }
    if (strcmp(cmd, CMD_START_EXAM) == 0) {
        handle_start_exam(s, sessions, max_clients, raw_line, args);
        return;
    }
    if (strcmp(cmd, CMD_SAVE_ANS) == 0) {
        handle_save_ans(s, raw_line, args);
        return;
    }
    if (strcmp(cmd, CMD_SUBMIT_EXAM) == 0) {
        handle_submit_exam(s, raw_line, args);
        return;
    }

    send_line(s->sockfd, "400|NOT_IMPLEMENTED");
    logger_log(s->ip, s->port, s->username, raw_line, CODE_BAD_REQUEST,
               "NOT_IMPLEMENTED");
}

void exam_tick_check(ClientSession sessions[], int max_clients, time_t now) {
    int room_count = 0;
    ExamRoom *rooms = room_get_all(&room_count);

    for (int i = 0; i < room_count; i++) {
        ExamRoom *room = &rooms[i];
        if (room->summary.status != ROOM_ONGOING) {
            continue;
        }
        if (now < room->summary.start_time + room->summary.duration_sec) {
            continue;
        }

        /* Exam time expired: auto-grade unsubmitted players and finish room */
        for (int j = 0; j < room->summary.player_count; j++) {
            RoomPlayer *p = &room->players[j];
            if (!p->submitted) {
                p->score = grade_player_saved(room, p);
                p->submitted = 1;
                p->submit_status = SUBMIT_TIMEOUT;
            }
        }

        room->summary.status = ROOM_FINISHED;
        room->summary.end_time = now;

        /* Persist finished room & results via Vinh's room_save_finished_to_history() */
        room_save_finished_to_history(room);

        /* Notify every connected player with their final score */
        int notified = 0;
        for (int j = 0; j < room->summary.player_count; j++) {
            RoomPlayer *p = &room->players[j];
            ClientSession *target =
                session_find_by_user(sessions, max_clients, p->username);
            if (target && target->active) {
                char msg[128];
                snprintf(msg, sizeof(msg), "200|EXAM_ENDED|%d|%d|%d",
                         room->summary.room_id, p->score,
                         room->summary.num_questions);
                if (send_line(target->sockfd, msg) == 0) {
                    notified++;
                }
                if (target->current_room_id == room->summary.room_id) {
                    target->current_room_id = -1;
                }
            }
        }

        char detail[96];
        snprintf(detail, sizeof(detail),
                 "EXAM_ENDED (TIMEOUT) ROOM_ID=%d PLAYERS=%d NOTIFIED=%d",
                 room->summary.room_id, room->summary.player_count, notified);
        logger_system("0.0.0.0", 0, "SYSTEM", detail);
    }
}

void exam_on_disconnect(ClientSession *s, ClientSession sessions[],
                        int max_clients) {
    /* Vinh (#9): Remove disconnected user from WAITING room */
    room_on_disconnect_waiting(s, sessions, max_clients);

    /* Tuan (#6): Clean up active practice session if any */
    if (s && s->active_practice_id != -1) {
        clear_user_practice(s->username);
        s->active_practice_id = -1;
    }

    /*
     * If user disconnects while in an ONGOING room, we intentionally keep their
     * RoomPlayer entry & saved answers intact so exam_tick_check() auto-grades
     * them on timeout and records their result in rooms_history.txt.
     */
}
