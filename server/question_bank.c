#include "question_bank.h"
#include "protocol.h"
#include "storage.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Question g_questions[MAX_QUESTIONS];
static int      g_question_count = 0;

int qb_init(void) {
    srand((unsigned int)time(NULL));
    int loaded = storage_load_questions(g_questions, MAX_QUESTIONS);
    if (loaded < 0) {
        g_question_count = 0;
        fprintf(stderr, "[SERVER] Error: could not load %s\n", PATH_QUESTIONS_FILE);
        return -1;
    }
    g_question_count = loaded;
    printf("[SERVER] Loaded %d questions from %s\n", g_question_count, PATH_QUESTIONS_FILE);
    return g_question_count;
}

int qb_count(void) {
    return g_question_count;
}

const Question *qb_get_at(int idx) {
    if (idx < 0 || idx >= g_question_count) return NULL;
    return &g_questions[idx];
}

const Question *qb_find_by_id(int q_id) {
    for (int i = 0; i < g_question_count; i++) {
        if (g_questions[i].id == q_id) {
            return &g_questions[i];
        }
    }
    return NULL;
}

int qb_pick_random(int count, int out_indices[]) {
    if (!out_indices || count <= 0 || count > g_question_count || count > MAX_EXAM_QUESTIONS) {
        return -1;
    }

    int pool[MAX_QUESTIONS];
    for (int i = 0; i < g_question_count; i++) {
        pool[i] = i;
    }

    /* Fisher-Yates shuffle */
    for (int i = g_question_count - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = pool[i];
        pool[i] = pool[j];
        pool[j] = tmp;
    }

    for (int i = 0; i < count; i++) {
        out_indices[i] = pool[i];
    }
    return count;
}

int qb_format_questions(const int indices[], int count, char *out_buf, size_t out_size) {
    if (!indices || !out_buf || out_size == 0 || count <= 0) {
        return -1;
    }

    size_t pos = 0;
    out_buf[0] = '\0';

    for (int i = 0; i < count; i++) {
        const Question *q = qb_get_at(indices[i]);
        if (!q) return -1;

        int written = snprintf(
            out_buf + pos, out_size - pos,
            "%s%d%c%s%c%s%c%s%c%s%c%s",
            (i == 0 ? "" : ";"),
            q->id, DELIM_SUBFIELD,
            q->text, DELIM_SUBFIELD,
            q->opt_a, DELIM_SUBFIELD,
            q->opt_b, DELIM_SUBFIELD,
            q->opt_c, DELIM_SUBFIELD,
            q->opt_d);

        if (written < 0 || (size_t)written >= out_size - pos) {
            return -1; /* Buffer too small */
        }
        pos += (size_t)written;
    }

    return (int)pos;
}

int qb_grade_answers(const int q_ids[], int num_q, const char *answers_str) {
    if (!q_ids || num_q <= 0 || num_q > MAX_EXAM_QUESTIONS) {
        return 0;
    }

    char user_ans[MAX_EXAM_QUESTIONS];
    memset(user_ans, 0, sizeof(user_ans));

    if (answers_str && answers_str[0] != '\0') {
        const char *p = answers_str;
        while (*p != '\0') {
            const char *comma = strchr(p, DELIM_PAIR_SEP);
            size_t tok_len = comma ? (size_t)(comma - p) : strlen(p);

            if (tok_len > 0 && tok_len < 32) {
                char tok[32];
                memcpy(tok, p, tok_len);
                tok[tok_len] = '\0';

                char *colon = strchr(tok, DELIM_PAIR_KV);
                if (colon && colon[1] != '\0' && colon[2] == '\0') {
                    *colon = '\0';
                    char *endptr = NULL;
                    long qid = strtol(tok, &endptr, 10);
                    char ans = (char)toupper((unsigned char)colon[1]);

                    if (tok[0] != '\0' && *endptr == '\0' && qid > 0 &&
                        (ans == 'A' || ans == 'B' || ans == 'C' || ans == 'D')) {
                        for (int i = 0; i < num_q; i++) {
                            if (q_ids[i] == (int)qid) {
                                user_ans[i] = ans;
                                break;
                            }
                        }
                    }
                }
            }

            if (!comma) break;
            p = comma + 1;
        }
    }

    int correct = 0;
    for (int i = 0; i < num_q; i++) {
        if (user_ans[i] == 0) continue;
        const Question *q = qb_find_by_id(q_ids[i]);
        if (q && user_ans[i] == q->correct_ans) {
            correct++;
        }
    }
    return correct;
}

