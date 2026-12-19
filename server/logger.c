#include "logger.h"
#include "protocol.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static FILE *g_log_fp = NULL;

static void format_timestamp(char *buf, size_t size) {
    time_t now = time(NULL);
    struct tm tm_now;
    localtime_r(&now, &tm_now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", &tm_now);
}

/*
 * Sanitize a command before writing to server.log:
 * - Mask password field for REGISTER and LOGIN commands (***).
 * - Replace double quotes and control characters so CMD="..." stays well-formed.
 * - Truncate overly long commands (e.g., 50-question SUBMIT_EXAM) with "...".
 */
static void sanitize_command(const char *cmd, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (!cmd) {
        out[0] = '\0';
        return;
    }

    size_t out_len = 0;

    if (strncmp(cmd, "LOGIN|", 6) == 0 || strncmp(cmd, "REGISTER|", 9) == 0) {
        const char *first_bar = strchr(cmd, '|');
        const char *second_bar = first_bar ? strchr(first_bar + 1, '|') : NULL;
        if (second_bar) {
            size_t prefix_len = (size_t)(second_bar - cmd + 1);
            if (prefix_len + 4 <= out_size) {
                memcpy(out, cmd, prefix_len);
                memcpy(out + prefix_len, "***", 4);
                out_len = prefix_len + 3;
            }
        }
    }

    if (out_len == 0) {
        size_t cmd_len = strlen(cmd);
        if (cmd_len >= out_size) {
            size_t keep = (out_size > 4) ? (out_size - 4) : (out_size - 1);
            memcpy(out, cmd, keep);
            if (out_size > 4) {
                memcpy(out + keep, "...", 4);
                out_len = keep + 3;
            } else {
                out[keep] = '\0';
                out_len = keep;
            }
        } else {
            memcpy(out, cmd, cmd_len + 1);
            out_len = cmd_len;
        }
    }

    for (size_t i = 0; i < out_len; i++) {
        unsigned char c = (unsigned char)out[i];
        if (c == '"') {
            out[i] = '\'';
        } else if (c < 0x20 || c == 0x7f) {
            out[i] = ' ';
        }
    }
}

int logger_init(const char *filepath) {
    if (g_log_fp) {
        fclose(g_log_fp);
    }
    g_log_fp = fopen(filepath, "a");
    if (!g_log_fp) {
        return -1;
    }
    return 0;
}

void logger_log(const char *ip, int port, const char *username,
                const char *cmd, int status_code, const char *detail) {
    char ts[32];
    char safe_cmd[256];

    format_timestamp(ts, sizeof(ts));
    sanitize_command(cmd ? cmd : "", safe_cmd, sizeof(safe_cmd));

    const char *user_str = (username && username[0] != '\0') ? username : "GUEST";
    const char *ip_str = (ip && ip[0] != '\0') ? ip : "0.0.0.0";
    const char *detail_str = detail ? detail : "";

    if (g_log_fp) {
        fprintf(g_log_fp, "[%s] [%s:%d] [%s] CMD=\"%s\" -> %d (%s)\n",
                ts, ip_str, port, user_str, safe_cmd, status_code, detail_str);
        fflush(g_log_fp);
    }
}

void logger_system(const char *ip, int port, const char *username, const char *event_msg) {
    char ts[32];
    format_timestamp(ts, sizeof(ts));

    const char *user_str = (username && username[0] != '\0') ? username : "SYSTEM";
    const char *ip_str = (ip && ip[0] != '\0') ? ip : "0.0.0.0";
    const char *msg_str = event_msg ? event_msg : "";

    if (g_log_fp) {
        fprintf(g_log_fp, "[%s] [%s:%d] [%s] %s\n",
                ts, ip_str, port, user_str, msg_str);
        fflush(g_log_fp);
    }
}

void logger_close(void) {
    if (g_log_fp) {
        fflush(g_log_fp);
        fclose(g_log_fp);
        g_log_fp = NULL;
    }
}
