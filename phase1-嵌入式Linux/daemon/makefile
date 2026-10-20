CC:=gcc

.PHONY: tcp_server tcp_server_install tcp_server_clean

tcp_server: tcp_server.c
	-$(CC) -o $@ $^
tcp_server_install: tcp_server
	-install -d /opt/tcp-echo
	-install -m 755 ./tcp_server /opt/tcp-echo/
tcp_server_clean:
	-rm ./tcp_server
