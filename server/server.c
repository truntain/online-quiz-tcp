#include "protocol.h"
#include "framing.h"
#include "session.h"
#include "logger.h"
#include "storage.h"
#include "auth_handler.h"
#include "exam_handler.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t g_running = 1;

static void handle_signal(int sig) {
    (void)sig;
    g_running = 0;
}

static int is_exam_command(const char *cmd) {
    return strcmp(cmd, CMD_START_PRACTICE) == 0 ||
           strcmp(cmd, CMD_SUBMIT_PRACTICE) == 0 ||
           strcmp(cmd, CMD_CREATE_ROOM) == 0 ||
           strcmp(cmd, CMD_LIST_ROOMS) == 0 ||
           strcmp(cmd, CMD_JOIN_ROOM) == 0 ||
           strcmp(cmd, CMD_LEAVE_ROOM) == 0 ||
           strcmp(cmd, CMD_START_EXAM) == 0 ||
           strcmp(cmd, CMD_SAVE_ANS) == 0 ||
           strcmp(cmd, CMD_SUBMIT_EXAM) == 0 ||
           strcmp(cmd, CMD_VIEW_RESULTS) == 0;
}

static void dispatch_line(ClientSession *s, ClientSession sessions[], int max_clients,
                          const char *line) {
    if (!line || line[0] == '\0') {
        return; /* Ignore empty keepalive/blank lines */
    }

    char cmd[64];
    const char *bar = strchr(line, DELIM_FIELD);
    const char *args = NULL;

    if (bar) {
        size_t cmd_len = (size_t)(bar - line);
        if (cmd_len == 0 || cmd_len >= sizeof(cmd)) {
            send_line(s->sockfd, "400|UNKNOWN_COMMAND");
            logger_log(s->ip, s->port, s->username, line, CODE_BAD_REQUEST, "UNKNOWN_COMMAND");
            return;
        }
        memcpy(cmd, line, cmd_len);
        cmd[cmd_len] = '\0';
        args = bar + 1;
    } else {
        if (strlen(line) >= sizeof(cmd)) {
            send_line(s->sockfd, "400|UNKNOWN_COMMAND");
            logger_log(s->ip, s->port, s->username, line, CODE_BAD_REQUEST, "UNKNOWN_COMMAND");
            return;
        }
        strcpy(cmd, line);
        args = "";
    }

    if (strcmp(cmd, CMD_REGISTER) == 0) {
        handle_register(s, line, args);
    } else if (strcmp(cmd, CMD_LOGIN) == 0) {
        handle_login(s, sessions, max_clients, line, args);
    } else if (strcmp(cmd, CMD_LOGOUT) == 0) {
        handle_logout(s, sessions, max_clients, line);
    } else if (is_exam_command(cmd)) {
        if (!s->is_logged_in) {
            send_line(s->sockfd, "401|NOT_LOGGED_IN");
            logger_log(s->ip, s->port, s->username, line, CODE_UNAUTHORIZED, "NOT_LOGGED_IN");
            return;
        }
        handle_exam_command(s, sessions, max_clients, line, cmd, args);
    } else {
        send_line(s->sockfd, "400|UNKNOWN_COMMAND");
        logger_log(s->ip, s->port, s->username, line, CODE_BAD_REQUEST, "UNKNOWN_COMMAND");
    }
}

static int create_listen_socket(int port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt");
        close(fd);
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(fd);
        return -1;
    }

    if (listen(fd, 16) < 0) {
        perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc >= 2) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port: %s\n", argv[1]);
            return EXIT_FAILURE;
        }
    }

    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    if (logger_init(PATH_LOG_FILE) < 0) {
        fprintf(stderr, "Warning: could not open log file %s\n", PATH_LOG_FILE);
    }
    if (storage_init() < 0) {
        fprintf(stderr, "Error: failed to initialize storage\n");
        logger_close();
        return EXIT_FAILURE;
    }
    if (exam_init() < 0) {
        fprintf(stderr, "Error: failed to initialize exam engine\n");
        logger_close();
        return EXIT_FAILURE;
    }

    int listen_fd = create_listen_socket(port);
    if (listen_fd < 0) {
        logger_close();
        return EXIT_FAILURE;
    }

    ClientSession sessions[MAX_CLIENTS];
    session_init_all(sessions, MAX_CLIENTS);

    printf("[SERVER] Listening on 0.0.0.0:%d (select timeout=1s)\n", port);
    logger_system("0.0.0.0", port, "SYSTEM", "SERVER_STARTED");

    time_t last_tick = time(NULL);

    while (g_running) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(listen_fd, &readfds);
        int max_fd = listen_fd;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (sessions[i].active) {
                FD_SET(sessions[i].sockfd, &readfds);
                if (sessions[i].sockfd > max_fd) {
                    max_fd = sessions[i].sockfd;
                }
            }
        }

        struct timeval tv;
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int ready = select(max_fd + 1, &readfds, NULL, NULL, &tv);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            break;
        }

        /* 1. Accept new client connection */
        if (ready > 0 && FD_ISSET(listen_fd, &readfds)) {
            struct sockaddr_in client_addr;
            socklen_t addr_len = sizeof(client_addr);
            int client_fd = accept(listen_fd, (struct sockaddr *)&client_addr, &addr_len);
            if (client_fd >= 0) {
                char ip[MAX_IP_LEN] = "0.0.0.0";
                inet_ntop(AF_INET, &client_addr.sin_addr, ip, sizeof(ip));
                int client_port = ntohs(client_addr.sin_port);

                ClientSession *s = session_add(sessions, MAX_CLIENTS, client_fd, ip, client_port);
                if (!s) {
                    send_line(client_fd, "400|SERVER_FULL");
                    close(client_fd);
                    logger_system(ip, client_port, "GUEST", "CONNECTION_REJECTED (SERVER_FULL)");
                } else {
                    printf("[SERVER] Client connected: %s:%d (fd=%d)\n", ip, client_port, client_fd);
                    logger_system(ip, client_port, "GUEST", "CONNECTED");
                }
            }
        }

        /* 2. Process readable client sockets */
        if (ready > 0) {
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (!sessions[i].active) continue;
                int fd = sessions[i].sockfd;
                if (!FD_ISSET(fd, &readfds)) continue;

                int n = lb_recv_data(fd, &sessions[i].lb);
                if (n <= 0) {
                    const char *reason = (n == -2) ? "DISCONNECTED (LINE_OVERFLOW)" : "DISCONNECTED";
                    if (n == -2) {
                        send_line(fd, "400|LINE_TOO_LONG");
                    }
                    printf("[SERVER] Client disconnected: %s:%d (user=%s)\n",
                           sessions[i].ip, sessions[i].port,
                           sessions[i].is_logged_in ? sessions[i].username : "GUEST");
                    logger_system(sessions[i].ip, sessions[i].port,
                                  sessions[i].is_logged_in ? sessions[i].username : "GUEST",
                                  reason);
                    exam_on_disconnect(&sessions[i], sessions, MAX_CLIENTS);
                    session_remove(&sessions[i]);
                    continue;
                }

                char line[MAX_LINE_LEN];
                while (sessions[i].active && lb_pop_line(&sessions[i].lb, line, sizeof(line))) {
                    dispatch_line(&sessions[i], sessions, MAX_CLIENTS, line);
                }
            }
        }

        /* 3. Periodic 1-second timer check for exam timeouts */
        time_t now = time(NULL);
        if (now != last_tick) {
            last_tick = now;
            exam_tick_check(sessions, MAX_CLIENTS, now);
        }
    }

    printf("\n[SERVER] Shutting down...\n");
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (sessions[i].active) {
            exam_on_disconnect(&sessions[i], sessions, MAX_CLIENTS);
            session_remove(&sessions[i]);
        }
    }
    close(listen_fd);
    logger_system("0.0.0.0", port, "SYSTEM", "SERVER_STOPPED");
    logger_close();
    return EXIT_SUCCESS;
}
