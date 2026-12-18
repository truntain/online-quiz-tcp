#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

/* Ensure data files exist on startup. Returns 0 on success, -1 on failure. */
int storage_init(void);

/* User persistence (data/users.txt) */
int storage_user_exists(const char *username);
int storage_verify_user(const char *username, const char *password);
int storage_add_user(const char *username, const char *password);

/* Question bank (data/questions.txt) - TODO(Tuan): separated into question_bank */
int storage_load_questions(Question questions[], int max_questions);

/* Room history & results (data/rooms_history.txt) - Vinh (#12) */
int storage_append_room_history(const RoomSummary *room,
                                const ResultEntry results[], int result_count);
int storage_load_room_history(RoomSummary rooms[], int max_rooms);
int storage_load_room_results(int room_id, ResultEntry results[], int max_results);

#endif /* STORAGE_H */
