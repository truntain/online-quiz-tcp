#ifndef EXAM_ROOM_H
#define EXAM_ROOM_H

#include <time.h>
#include "protocol.h"
#include "types.h"

typedef struct {
    int          active;
    char         username[MAX_USERNAME_LEN];
    int          submitted;                         /* 0 = not submitted, 1 = submitted */
    int          score;
    SubmitStatus submit_status;                     /* SUBMIT_NONE / SUBMIT_EARLY / SUBMIT_TIMEOUT */
    char         saved_answers[MAX_EXAM_QUESTIONS]; /* 'A'..'D' or 0, indexed by room->question_ids */
} RoomPlayer;

typedef struct {
    int        active;
    int        room_id;
    char       room_name[MAX_ROOM_NAME_LEN];
    char       host_username[MAX_USERNAME_LEN];
    int        num_questions;
    int        duration_sec;
    RoomStatus status;                              /* ROOM_WAITING / ROOM_ONGOING / ROOM_FINISHED */
    time_t     start_time;
    time_t     end_time;

    int        question_ids[MAX_EXAM_QUESTIONS];    /* Populated on START_EXAM */

    RoomPlayer players[MAX_ROOM_PLAYERS];
    int        player_count;
} ExamRoom;

/* Shared room state helpers (usable by Vinh's room commands and automated tests) */
ExamRoom *exam_find_room(int room_id);
ExamRoom *exam_create_room_entry(const char *room_name, const char *host_username,
                                 int num_questions, int duration_sec);
int       exam_add_player_entry(ExamRoom *room, const char *username);

#endif /* EXAM_ROOM_H */

