CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LDLIBS = -lncurses -lz

NET_OBJS = network/exemple.o
TRANSFER_OBJS = transfer/exemple.o
SERVER_OBJS = server/exemple.o
CLIENT_OBJS = client/exemple.o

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