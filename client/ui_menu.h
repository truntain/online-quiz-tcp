#ifndef UI_MENU_H
#define UI_MENU_H

#include "framing.h"
#include "protocol.h"

typedef struct {
    int        sockfd;
    LineBuffer lb;
    int        is_logged_in;
    char       username[MAX_USERNAME_LEN];
    int        current_room_id;
} ClientContext;

/*
 * - ui_auth_loop (Thanh - #3, #4): Login / Register / Exit screen
 * - ui_main_loop (TODO(Vinh) - #7, #8, #9, #12): Main menu after login
 * - ui_waiting_room_loop (TODO(Vinh) - #9): Real-time waiting room using select(STDIN, sockfd)
 */
int  ui_auth_loop(ClientContext *ctx);
void ui_main_loop(ClientContext *ctx);
void ui_waiting_room_loop(ClientContext *ctx, int room_id, int is_host);

#endif /* UI_MENU_H */
