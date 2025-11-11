CC = gcc
CFLAGS = -Wall
LIBS = -lssl -lcrypto

all: server client rclient

server: server.c
	$(CC) $(CFLAGS) -o server server.c $(LIBS)

client: client.c
	$(CC) $(CFLAGS) -o client client.c $(LIBS)

rclient: rclient.c
	$(CC) $(CFLAGS) -o rclient rclient.c $(LIBS)

certs:
	@if [ -x ./generate_certs.sh ]; then \
		echo "Generating certificates..."; \
		./generate_certs.sh; \
	else \
		echo "Error. generate_certs.sh not found or not executable"; \
		exit 1; \
	fi

clean:
	rm -f server client rclient *.o
	rm -rf certs