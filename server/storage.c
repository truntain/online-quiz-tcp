#include "storage.h"
#include "protocol.h"

#include <ctype.h>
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
  if (!username || username[0] == '\0')
    return 0;

  FILE *fp = fopen(PATH_USERS_FILE, "r");
  if (!fp)
    return 0;

  char line[256];
  int found = 0;
  while (fgets(line, sizeof(line), fp)) {
    char *bar = strchr(line, '|');
    if (!bar)
      continue;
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
  if (!username || !password)
    return 0;

  FILE *fp = fopen(PATH_USERS_FILE, "r");
  if (!fp)
    return 0;

  char line[256];
  int ok = 0;
  while (fgets(line, sizeof(line), fp)) {
    line[strcspn(line, "\r\n")] = '\0';
    char *bar1 = strchr(line, '|');
    if (!bar1)
      continue;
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
  if (!username || !password)
    return -1;

  FILE *fp = fopen(PATH_USERS_FILE, "a");
  if (!fp)
    return -1;

  fprintf(fp, "%s|%s|%ld\n", username, password, (long)time(NULL));
  fflush(fp);
  fclose(fp);
  return 0;
}

int storage_load_questions(Question questions[], int max_questions) {
  if (!questions || max_questions <= 0)
    return -1;

  FILE *fp = fopen(PATH_QUESTIONS_FILE, "r");
  if (!fp)
    return -1;

  char line[1024];
  int count = 0;

  while (count < max_questions && fgets(line, sizeof(line), fp)) {
    line[strcspn(line, "\r\n")] = '\0';
    if (line[0] == '\0' || line[0] == '#') {
      continue;
    }

    /* Expected 7 fields: id|text|opt_a|opt_b|opt_c|opt_d|correct_ans */
    char *fields[7];
    char *p = line;
    int valid = 1;

    for (int i = 0; i < 6; i++) {
      fields[i] = p;
      char *bar = strchr(p, DELIM_FIELD);
      if (!bar) {
        valid = 0;
        break;
      }
      *bar = '\0';
      p = bar + 1;
    }
    if (!valid)
      continue;
    fields[6] = p;

    /* Reject extra unexpected delimiters */
    if (strchr(fields[6], DELIM_FIELD) != NULL)
      continue;

    /* Parse positive integer ID */
    char *endptr = NULL;
    long id = strtol(fields[0], &endptr, 10);
    if (fields[0][0] == '\0' || *endptr != '\0' || id <= 0)
      continue;

    /* Validate non-empty text/options and answer in {A,B,C,D} */
    if (fields[1][0] == '\0' || fields[2][0] == '\0' || fields[3][0] == '\0' ||
        fields[4][0] == '\0' || fields[5][0] == '\0' || fields[6][0] == '\0' ||
        fields[6][1] != '\0') {
      continue;
    }

    char ans = (char)toupper((unsigned char)fields[6][0]);
    if (ans != 'A' && ans != 'B' && ans != 'C' && ans != 'D') {
      continue;
    }

    Question *q = &questions[count];
    q->id = (int)id;
    snprintf(q->text, sizeof(q->text), "%s", fields[1]);
    snprintf(q->opt_a, sizeof(q->opt_a), "%s", fields[2]);
    snprintf(q->opt_b, sizeof(q->opt_b), "%s", fields[3]);
    snprintf(q->opt_c, sizeof(q->opt_c), "%s", fields[4]);
    snprintf(q->opt_d, sizeof(q->opt_d), "%s", fields[5]);
    q->correct_ans = ans;
    count++;
  }

  fclose(fp);
  return count;
}

int storage_append_room_history(const RoomSummary *room,
                                const ResultEntry results[], int result_count) {
  (void)room;
  (void)results;
  (void)result_count;
  /* TODO(Vinh): Append ROOM|... and RESULT|... lines to data/rooms_history.txt
   */
  return 0;
}

int storage_load_room_history(RoomSummary rooms[], int max_rooms) {
  (void)rooms;
  (void)max_rooms;
  /* TODO(Vinh): Load FINISHED rooms from data/rooms_history.txt on startup */
  return 0;
}
