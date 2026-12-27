CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LDLIBS = -lncurses -lz

NET_OBJS = network/network.o
TRANSFER_OBJS = transfer/transfer.o
SERVER_OBJS = server/main.o server/server_args.o server/safe_path.o server/cmd_list.o server/auth.o
CLIENT_OBJS = client/main.o client/client_args.o client/client_list.o

all: server client

server: $(NET_OBJS) $(TRANSFER_OBJS) $(SERVER_OBJS)
	$(CC) $(CFLAGS) $^ -o ftp_server $(LDLIBS)

client: $(NET_OBJS) $(TRANSFER_OBJS) $(CLIENT_OBJS)
	$(CC) $(CFLAGS) $^ -o ftp_client $(LDLIBS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: all clean

clean:
	rm -f $(NET_OBJS) $(TRANSFER_OBJS) $(SERVER_OBJS) $(CLIENT_OBJS) ftp_server ftp_client