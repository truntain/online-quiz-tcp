#ifndef QUESTION_BANK_H
#define QUESTION_BANK_H

#include <stddef.h>
#include "types.h"

/* Load question bank from data/questions.txt into RAM. Returns count >= 0, or -1 on error. */
int qb_init(void);

/* Number of questions currently loaded in RAM */
int qb_count(void);

/* Lookup a question by its ID. Returns NULL if not found. */
const Question *qb_find_by_id(int q_id);

/*
 * Pick `count` unique random question indices into `out_indices` using Fisher-Yates shuffle.
 * Returns `count` on success, or -1 if `count` is invalid.
 */
int qb_pick_random(int count, int out_indices[]);

/* Return pointer to question by internal index [0..qb_count()-1]. */
const Question *qb_get_at(int idx);

/*
 * Serialize questions at `indices[0..count-1]` into `<ds_cau_hoi>` format:
 *   q_id~text~opt_a~opt_b~opt_c~opt_d;...
 * Never includes `correct_ans`.
 * Returns number of bytes written (excluding NUL), or -1 if buffer is too small.
 */
int qb_format_questions(const int indices[], int count, char *out_buf, size_t out_size);

/*
 * Grade an answer list string ("q1:A,q2:C,q3:N") against the expected `q_ids[0..num_q-1]`.
 * Protects against duplicate q_id entries (last valid entry per question wins).
 * Returns number of correct answers [0..num_q].
 */
int qb_grade_answers(const int q_ids[], int num_q, const char *answers_str);

#endif /* QUESTION_BANK_H */

