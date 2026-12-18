#include "ui_menu.h"
#include "exam_runner.h"
#include "net_client.h"

#include <stdio.h>
#include <string.h>

static int read_stdin_line(char *buf, size_t size) {
    if (!fgets(buf, (int)size, stdin)) {
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

/*
 * Thanh (#3, #4): Man hinh Dang nhap / Dang ky / Thoat phia Client.
 * Tra ve:
 *   1 : Dang nhap thanh cong (ctx->is_logged_in = 1, ctx->username da cap nhat)
 *   0 : Nguoi dung chon Thoat hoac mat ket noi Server
 */
int ui_auth_loop(ClientContext *ctx) {
    char choice[32];
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
    char cmd[256];
    char resp[MAX_LINE_LEN];

    while (1) {
        printf("\n========== THI TRAC NGHIEM TRUC TUYEN (TCP) ==========\n");
        printf("1. Dang nhap (LOGIN)\n");
        printf("2. Dang ky tai khoan moi (REGISTER)\n");
        printf("0. Thoat\n");
        printf("Chon chuc nang: ");
        fflush(stdout);

        if (!read_stdin_line(choice, sizeof(choice))) {
            return 0;
        }

        if (strcmp(choice, "0") == 0) {
            return 0;
        } else if (strcmp(choice, "1") == 0 || strcmp(choice, "2") == 0) {
            int is_login = (strcmp(choice, "1") == 0);

            printf("Username (3-29 ky tu A-Z, a-z, 0-9, _): ");
            fflush(stdout);
            if (!read_stdin_line(username, sizeof(username))) return 0;

            printf("Password (toi thieu 3 ky tu, khong khoang trang): ");
            fflush(stdout);
            if (!read_stdin_line(password, sizeof(password))) return 0;

            snprintf(cmd, sizeof(cmd), "%s|%s|%s",
                     is_login ? CMD_LOGIN : CMD_REGISTER, username, password);

            if (net_send_cmd(ctx->sockfd, cmd) < 0) {
                printf("[CLIENT] Loi gui lenh toi Server.\n");
                return 0;
            }

            int r = net_recv_line(ctx->sockfd, &ctx->lb, resp, sizeof(resp));
            if (r <= 0) {
                printf("[CLIENT] Mat ket noi voi Server.\n");
                return 0;
            }

            if (is_login) {
                if (strncmp(resp, "200|LOGIN_OK|", 13) == 0) {
                    ctx->is_logged_in = 1;
                    strncpy(ctx->username, resp + 13, sizeof(ctx->username) - 1);
                    ctx->username[sizeof(ctx->username) - 1] = '\0';
                    printf("[OK] Dang nhap thanh cong! Xin chao %s.\n", ctx->username);
                    return 1;
                } else if (strcmp(resp, "401|INVALID_CREDENTIALS") == 0) {
                    printf("[LOI] Sai ten dang nhap hoac mat khau.\n");
                } else if (strcmp(resp, "401|ALREADY_LOGGED_IN") == 0) {
                    printf("[LOI] Tai khoan nay dang duoc dang nhap o thiet bi khac.\n");
                } else {
                    printf("[SERVER] %s\n", resp);
                }
            } else {
                if (strcmp(resp, "200|REGISTER_OK") == 0) {
                    printf("[OK] Dang ky thanh cong! Ban co the dang nhap ngay bay gio.\n");
                } else if (strcmp(resp, "400|USERNAME_EXISTS") == 0) {
                    printf("[LOI] Ten dang nhap da ton tai, vui long chon ten khac.\n");
                } else if (strcmp(resp, "400|INVALID_FORMAT") == 0) {
                    printf("[LOI] Dinh dang username/password khong hop le.\n");
                } else {
                    printf("[SERVER] %s\n", resp);
                }
            }
        } else {
            printf("Lua chon khong hop le, vui long chon 0, 1 hoac 2.\n");
        }
    }
}

void ui_main_loop(ClientContext *ctx) {
    (void)ctx;
    /* TODO(Vinh): Implement Main menu (Practice -> Tuan's runner, Create/List/Join Room, View Results, Logout) */
    printf("[UI] Main menu not implemented yet (TODO: Vinh). Dung './client_app <ip> <port> --raw' de test lenh raw.\n");
    ctx->is_logged_in = 0;
}

void ui_waiting_room_loop(ClientContext *ctx, int room_id, int is_host) {
    (void)ctx;
    (void)room_id;
    (void)is_host;
    /* TODO(Vinh): Implement waiting room using select(STDIN_FILENO, ctx->sockfd) */
    printf("[UI] Waiting room not implemented yet (TODO: Vinh)\n");
}
