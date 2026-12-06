#include "ui_menu.h"
#include "exam_runner.h"
#include "net_client.h"

#include <stdio.h>

int ui_auth_loop(ClientContext *ctx) {
    (void)ctx;
    /* TODO(Tuan): Implement Register / Login menu */
    printf("[UI] Auth menu not implemented yet (TODO: Tuan)\n");
    return 0;
}

void ui_main_loop(ClientContext *ctx) {
    (void)ctx;
    /* TODO(Tuan): Implement Main menu (Practice, Rooms, Results, Logout) */
    printf("[UI] Main menu not implemented yet (TODO: Tuan)\n");
}

void ui_waiting_room_loop(ClientContext *ctx, int room_id, int is_host) {
    (void)ctx;
    (void)room_id;
    (void)is_host;
    /* TODO(Tuan): Implement waiting room using select(STDIN_FILENO, ctx->sockfd) */
    printf("[UI] Waiting room not implemented yet (TODO: Tuan)\n");
}
