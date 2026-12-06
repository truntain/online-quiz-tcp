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

/* Mask password field for REGISTER and LOGIN commands before logging */
static void sanitize_command(const char *cmd, char *out, size_t out_size) {
    if (!cmd || out_size == 0) {
        if (out && out_size > 0) out[0] = '\0';
        return;
    }

    if (strncmp(cmd, "LOGIN|", 6) == 0 || strncmp(cmd, "REGISTER|", 9) == 0) {
        const char *first_bar = strchr(cmd, '|');
        const char *second_bar = first_bar ? strchr(first_bar + 1, '|') : NULL;
        if (second_bar) {
            size_t prefix_len = (size_t)(second_bar - cmd + 1);
            if (prefix_len + 4 < out_size) {
                memcpy(out, cmd, prefix_len);
                memcpy(out + prefix_len, "***", 4);
                return;
            }
        }
    }

    strncpy(out, cmd, out_size - 1);
    out[out_size - 1] = '\0';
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
