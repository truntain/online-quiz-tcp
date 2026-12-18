#include "storage.h"
#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void ensure_file_exists(const char *path) {
    FILE *fp = fopen(path, "a");
    if (fp) {
        fclose(fp);
    }
}

int storage_init(void) {
    ensure_file_exists(PATH_USERS_FILE);
    ensure_file_exists(PATH_HISTORY_FILE);
    return 0;
}

int storage_user_exists(const char *username) {
    if (!username || username[0] == '\0') return 0;

    FILE *fp = fopen(PATH_USERS_FILE, "r");
    if (!fp) return 0;

    char line[256];
    int found = 0;
    while (fgets(line, sizeof(line), fp)) {
        char *bar = strchr(line, '|');
        if (!bar) continue;
        *bar = '\0';
        if (strcmp(line, username) == 0) {
            found = 1;
            break;
        }
    }

    fclose(fp);
    return found;
}

int storage_verify_user(const char *username, const char *password) {
    if (!username || !password) return 0;

    FILE *fp = fopen(PATH_USERS_FILE, "r");
    if (!fp) return 0;

    char line[256];
    int ok = 0;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        char *bar1 = strchr(line, '|');
        if (!bar1) continue;
        *bar1 = '\0';

        char *pass_start = bar1 + 1;
        char *bar2 = strchr(pass_start, '|');
        if (bar2) {
            *bar2 = '\0';
        }

        if (strcmp(line, username) == 0 && strcmp(pass_start, password) == 0) {
            ok = 1;
            break;
        }
    }

    fclose(fp);
    return ok;
}

int storage_add_user(const char *username, const char *password) {
    if (!username || !password) return -1;

    FILE *fp = fopen(PATH_USERS_FILE, "a");
    if (!fp) return -1;

    fprintf(fp, "%s|%s|%ld\n", username, password, (long)time(NULL));
    fflush(fp);
    fclose(fp);
    return 0;
}

int storage_load_questions(Question questions[], int max_questions) {
    (void)questions;
    (void)max_questions;
    /* TODO(Tuan): Parse data/questions.txt into questions[] and return count */
    return 0;
}

static const char *submit_status_to_str(SubmitStatus st) {
    switch (st) {
        case SUBMIT_EARLY:   return "EARLY";
        case SUBMIT_TIMEOUT: return "TIMEOUT";
        default:             return "NONE";
    }
}

static SubmitStatus str_to_submit_status(const char *s) {
    if (!s) return SUBMIT_NONE;
    if (strcmp(s, "EARLY") == 0) return SUBMIT_EARLY;
    if (strcmp(s, "TIMEOUT") == 0) return SUBMIT_TIMEOUT;
    return SUBMIT_NONE;
}

static int split_pipe_fields(char *line, char *fields[], int max_fields) {
    int count = 0;
    char *p = line;
    while (count < max_fields) {
        fields[count++] = p;
        char *bar = strchr(p, DELIM_FIELD);
        if (!bar) {
            break;
        }
        *bar = '\0';
        p = bar + 1;
    }
    return count;
}

int storage_append_room_history(const RoomSummary *room,
                                const ResultEntry results[], int result_count) {
    if (!room) return -1;

    FILE *fp = fopen(PATH_HISTORY_FILE, "a");
    if (!fp) return -1;

    fprintf(fp, "ROOM|%d|%s|%s|%d|%d|FINISHED|%ld|%ld\n",
            room->room_id,
            room->room_name,
            room->host_username,
            room->num_questions,
            room->duration_sec,
            (long)room->start_time,
            (long)room->end_time);

    if (results && result_count > 0) {
        for (int i = 0; i < result_count; i++) {
            fprintf(fp, "RESULT|%d|%s|%d|%d|%s\n",
                    room->room_id,
                    results[i].username,
                    results[i].score,
                    results[i].total_questions,
                    submit_status_to_str(results[i].submit_status));
        }
    }

    fflush(fp);
    fclose(fp);
    return 0;
}

int storage_load_room_history(RoomSummary rooms[], int max_rooms) {
    if (!rooms || max_rooms <= 0) return 0;

    FILE *fp = fopen(PATH_HISTORY_FILE, "r");
    if (!fp) return 0;

    char line[512];
    int count = 0;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "ROOM|", 5) != 0) {
            continue;
        }
        if (count >= max_rooms) {
            break;
        }

        char *fields[10];
        int n = split_pipe_fields(line, fields, 10);
        if (n < 9) {
            continue;
        }

        RoomSummary *r = &rooms[count];
        memset(r, 0, sizeof(RoomSummary));
        r->room_id = atoi(fields[1]);
        strncpy(r->room_name, fields[2], sizeof(r->room_name) - 1);
        strncpy(r->host_username, fields[3], sizeof(r->host_username) - 1);
        r->num_questions = atoi(fields[4]);
        r->duration_sec = atoi(fields[5]);
        r->status = ROOM_FINISHED;
        r->start_time = (time_t)atol(fields[7]);
        r->end_time = (time_t)atol(fields[8]);
        r->player_count = 0;
        count++;
    }

    fclose(fp);
    return count;
}

int storage_load_room_results(int room_id, ResultEntry results[], int max_results) {
    if (room_id <= 0 || !results || max_results <= 0) return 0;

    FILE *fp = fopen(PATH_HISTORY_FILE, "r");
    if (!fp) return 0;

    char line[512];
    int count = 0;
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (strncmp(line, "RESULT|", 7) != 0) {
            continue;
        }

        char *fields[8];
        int n = split_pipe_fields(line, fields, 8);
        if (n < 6) {
            continue;
        }

        if (atoi(fields[1]) != room_id) {
            continue;
        }
        if (count >= max_results) {
            break;
        }

        ResultEntry *e = &results[count];
        memset(e, 0, sizeof(ResultEntry));
        strncpy(e->username, fields[2], sizeof(e->username) - 1);
        e->score = atoi(fields[3]);
        e->total_questions = atoi(fields[4]);
        e->submit_status = str_to_submit_status(fields[5]);
        count++;
    }

    fclose(fp);
    return count;
}
