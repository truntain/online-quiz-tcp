#ifndef TYPES_H
#define TYPES_H

#include <time.h>
#include "protocol.h"

typedef enum {
    ROOM_WAITING  = 0,
    ROOM_ONGOING  = 1,
    ROOM_FINISHED = 2
} RoomStatus;

typedef enum {
    SUBMIT_NONE    = 0,
    SUBMIT_EARLY   = 1,
    SUBMIT_TIMEOUT = 2
} SubmitStatus;

typedef struct {
    int  id;
    char text[MAX_QUESTION_TEXT_LEN];
    char opt_a[MAX_OPTION_LEN];
    char opt_b[MAX_OPTION_LEN];
    char opt_c[MAX_OPTION_LEN];
    char opt_d[MAX_OPTION_LEN];
    char correct_ans; /* 'A', 'B', 'C', 'D' */
} Question;

typedef struct {
    int        room_id;
    char       room_name[MAX_ROOM_NAME_LEN];
    char       host_username[MAX_USERNAME_LEN];
    int        num_questions;
    int        duration_sec;
    int        player_count;
    RoomStatus status;
    time_t     start_time;
    time_t     end_time;
} RoomSummary;

typedef struct {
    char         username[MAX_USERNAME_LEN];
    int          score;
    int          total_questions;
    SubmitStatus submit_status;
} ResultEntry;

#endif /* TYPES_H */
