#ifndef LOGGER_H
#define LOGGER_H

/* Open log file in append mode. Returns 0 on success, -1 on failure. */
int  logger_init(const char *filepath);

/* Write a formatted command/event entry to server.log and flush immediately. */
void logger_log(const char *ip, int port, const char *username,
                const char *cmd, int status_code, const char *detail);

/* Write a plain system event (startup, shutdown, connect, disconnect). */
void logger_system(const char *ip, int port, const char *username, const char *event_msg);

void logger_close(void);

#endif /* LOGGER_H */
