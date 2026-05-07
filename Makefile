CC      = gcc
CFLAGS  = -Wall -Wextra -g -I./include
LDFLAGS = -lpthread

SERVER_SRCS = server/main_server.c  \
              server/shared_data.c  \
              server/protocol.c     \
              server/socket_server.c \
              modules/vols.c        \
              modules/passagers.c   \
              modules/pistes.c      \
              modules/alertes.c

CLIENT_SRCS = client/client.c

all: serveur client_erp
	@echo "Compilation OK  =>  ./serveur  |  ./client_erp [ip] [port]"

serveur: $(SERVER_SRCS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

client_erp: $(CLIENT_SRCS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f serveur client_erp

.PHONY: all clean
