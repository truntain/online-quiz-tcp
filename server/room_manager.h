#ifndef ROOM_MANAGER_H
#define ROOM_MANAGER_H

#include "protocol.h"
#include "session.h"
#include "types.h"

/*
 * Nguyen Sy Vinh (#5, #7, #8, #9, #12):
 * Quan ly vong doi phong thi (ExamRoom), phan quyen truy cap (403),
 * danh sach phong, tham gia/roi phong cho va xem/luu ket qua thi.
 */

typedef struct {
    char         username[MAX_USERNAME_LEN];
    int          submitted;                   /* 0 = chua nop, 1 = da nop */
    int          score;
    SubmitStatus submit_status;               /* SUBMIT_NONE / EARLY / TIMEOUT */
    char         answers[MAX_EXAM_QUESTIONS]; /* 'A'..'D' hoac 'N' (chua chon) */
} RoomPlayer;

typedef struct {
    RoomSummary summary;                      /* room_id, name, host, num_q, duration, player_count, status, start/end_time */
    RoomPlayer  players[MAX_ROOM_PLAYERS];
    int         question_ids[MAX_EXAM_QUESTIONS]; /* Tuan dien khi START_EXAM */
} ExamRoom;

/* Khoi tao danh sach phong & nap lich su phong FINISHED tu data/rooms_history.txt */
int room_manager_init(void);

/*
 * Xu ly cac lenh thuoc pham vi quan ly phong thi:
 * CREATE_ROOM, LIST_ROOMS, JOIN_ROOM, LEAVE_ROOM, VIEW_RESULTS.
 * Tra ve 1 neu da xu ly lenh, 0 neu cmd khong thuoc nhom lenh phong.
 */
int room_handle_command(ClientSession *s, ClientSession sessions[], int max_clients,
                        const char *raw_line, const char *cmd, const char *args);

/* Don dep trang thai khi client ngat ket noi/logout trong phong WAITING */
void room_on_disconnect_waiting(ClientSession *s, ClientSession sessions[], int max_clients);

/* Helper expose cho Tuan dung trong START_EXAM, SAVE_ANS, SUBMIT_EXAM, exam_tick_check */
ExamRoom *room_find_by_id(int room_id);
ExamRoom *room_get_all(int *out_count);
int       room_find_player_index(const ExamRoom *room, const char *username);
int       room_is_host(const ExamRoom *room, const char *username);
int       room_save_finished_to_history(const ExamRoom *room);

#endif /* ROOM_MANAGER_H */
