CC      := gcc
CFLAGS  := -Wall -Wextra -g -Icommon
BUILD   := build

COMMON_SRCS := common/framing.c

SERVER_SRCS := server/server.c \
               server/session.c \
               server/logger.c \
               server/auth_handler.c \
               server/storage.c \
               server/room_manager.c \
               server/question_bank.c \
               server/exam_handler.c

CLIENT_SRCS := client/client.c \
               client/net_client.c \
               client/ui_menu.c \
               client/exam_runner.c

COMMON_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(COMMON_SRCS))
SERVER_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(SERVER_SRCS))
CLIENT_OBJS := $(patsubst %.c,$(BUILD)/%.o,$(CLIENT_SRCS))

.PHONY: all server client clean run-server run-client

all: server client

server: server_app

client: client_app

server_app: $(COMMON_OBJS) $(SERVER_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

client_app: $(COMMON_OBJS) $(CLIENT_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run-server: server_app
	./server_app 8888

run-client: client_app
	./client_app 127.0.0.1 8888

clean:
	rm -rf $(BUILD) server_app client_app
