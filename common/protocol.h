#ifndef PROTOCOL_H
#define PROTOCOL_H

/* Network & capacity limits */
#define DEFAULT_PORT          8888
#define MAX_LINE_LEN          16384
#define MAX_CLIENTS           64
#define MAX_ROOMS             50
#define MAX_ROOM_PLAYERS      32
#define MAX_QUESTIONS         200
#define MAX_EXAM_QUESTIONS    50

/* Field length limits */
#define MAX_USERNAME_LEN      32
#define MAX_PASSWORD_LEN      64
#define MAX_ROOM_NAME_LEN     64
#define MAX_QUESTION_TEXT_LEN 256
#define MAX_OPTION_LEN        128
#define MAX_IP_LEN            46

/* Delimiters */
#define DELIM_FIELD           '|'
#define DELIM_ITEM            ';'
#define DELIM_SUBFIELD        '~'
#define DELIM_PAIR_SEP        ','
#define DELIM_PAIR_KV         ':'

/* Data file paths */
#define PATH_USERS_FILE       "data/users.txt"
#define PATH_QUESTIONS_FILE   "data/questions.txt"
#define PATH_HISTORY_FILE     "data/rooms_history.txt"
#define PATH_LOG_FILE         "data/server.log"

/* Response status codes */
#define CODE_OK               200
#define CODE_BAD_REQUEST      400
#define CODE_UNAUTHORIZED     401
#define CODE_FORBIDDEN        403
#define CODE_NOT_FOUND        404

/* Client -> Server commands */
#define CMD_REGISTER          "REGISTER"
#define CMD_LOGIN             "LOGIN"
#define CMD_LOGOUT            "LOGOUT"
#define CMD_START_PRACTICE    "START_PRACTICE"
#define CMD_SUBMIT_PRACTICE   "SUBMIT_PRACTICE"
#define CMD_CREATE_ROOM       "CREATE_ROOM"
#define CMD_LIST_ROOMS        "LIST_ROOMS"
#define CMD_JOIN_ROOM         "JOIN_ROOM"
#define CMD_LEAVE_ROOM        "LEAVE_ROOM"
#define CMD_START_EXAM        "START_EXAM"
#define CMD_SAVE_ANS          "SAVE_ANS"
#define CMD_SUBMIT_EXAM       "SUBMIT_EXAM"
#define CMD_VIEW_RESULTS      "VIEW_RESULTS"

#endif /* PROTOCOL_H */
