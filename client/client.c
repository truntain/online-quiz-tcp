#include "protocol.h"
#include "framing.h"
#include "net_client.h"
#include "ui_menu.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>

/*
 * Temporary raw console loop for testing TCP protocol during Project Base stage.
 * TODO(Tuan): Replace run_raw_console() call in main() with ui_auth_loop() + ui_main_loop().
 */
static void run_raw_console(ClientContext *ctx) {
    printf("=== CLIENT BASE CONSOLE (type raw protocol commands, or 'quit' to exit) ===\n");
    printf("Examples:\n");
    printf("  REGISTER|tuan_npa|123456\n");
    printf("  LOGIN|tuan_npa|123456\n");
    printf("  LIST_ROOMS\n");
    printf("  LOGOUT\n");
    printf("---------------------------------------------------------------------------\n");

    char input[MAX_LINE_LEN];
    char server_line[MAX_LINE_LEN];

    while (1) {
        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);
        FD_SET(ctx->sockfd, &readfds);
        int max_fd = (ctx->sockfd > STDIN_FILENO) ? ctx->sockfd : STDIN_FILENO;

        int ready = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        /* Handle incoming lines from Server (including async pushes) */
        if (FD_ISSET(ctx->sockfd, &readfds)) {
            int n = lb_recv_data(ctx->sockfd, &ctx->lb);
            if (n <= 0) {
                printf("\n[CLIENT] Server closed connection.\n");
                break;
            }
            while (lb_pop_line(&ctx->lb, server_line, sizeof(server_line))) {
                printf("[SERVER] %s\n", server_line);
            }
        }

        /* Handle user command input from STDIN */
        if (FD_ISSET(STDIN_FILENO, &readfds)) {
            if (!fgets(input, sizeof(input), stdin)) {
                break;
            }
            input[strcspn(input, "\r\n")] = '\0';
            if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) {
                break;
            }
            if (input[0] == '\0') {
                continue;
            }
            if (net_send_cmd(ctx->sockfd, input) < 0) {
                printf("[CLIENT] Failed to send command.\n");
                break;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    const char *server_ip = "127.0.0.1";
    int port = DEFAULT_PORT;
    int raw_mode = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--raw") == 0) {
            raw_mode = 1;
        } else if (i == 1) {
            server_ip = argv[i];
        } else {
            port = atoi(argv[i]);
            if (port <= 0 || port > 65535) {
                fprintf(stderr, "Invalid port: %s\n", argv[i]);
                return EXIT_FAILURE;
            }
        }
    }

    signal(SIGPIPE, SIG_IGN);

    ClientContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.sockfd = net_connect(server_ip, port);
    if (ctx.sockfd < 0) {
        fprintf(stderr, "[CLIENT] Could not connect to %s:%d\n", server_ip, port);
        return EXIT_FAILURE;
    }
    lb_init(&ctx.lb);
    ctx.current_room_id = -1;

    printf("[CLIENT] Connected to %s:%d\n", server_ip, port);

    if (raw_mode) {
        run_raw_console(&ctx);
    } else {
        while (ui_auth_loop(&ctx)) {
            ui_main_loop(&ctx);
        }
    }

    net_disconnect(ctx.sockfd);
    printf("[CLIENT] Disconnected.\n");
    return EXIT_SUCCESS;
}
