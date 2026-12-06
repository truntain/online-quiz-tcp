#include "storage.h"
#include "protocol.h"

#include <stdio.h>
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
    /* TODO(Vinh): Parse data/questions.txt into questions[] and return count */
    return 0;
}

int storage_append_room_history(const RoomSummary *room,
                                const ResultEntry results[], int result_count) {
    (void)room;
    (void)results;
    (void)result_count;
    /* TODO(Vinh): Append ROOM|... and RESULT|... lines to data/rooms_history.txt */
    return 0;
}

int storage_load_room_history(RoomSummary rooms[], int max_rooms) {
    (void)rooms;
    (void)max_rooms;
    /* TODO(Vinh): Load FINISHED rooms from data/rooms_history.txt on startup */
    return 0;
}
