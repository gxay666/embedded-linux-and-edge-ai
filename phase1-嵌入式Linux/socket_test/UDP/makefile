.PHONY:udp_test udp_test_clean

CC := gcc
udp_test_executables:=udp_server udp_client

udp_server: udp_server.c
	-$(CC) -o $@ $^
udp_client: udp_client.c
	-$(CC) -o $@ $^
udp_test: $(udp_test_executables)
udp_test_clean:
	-rm ./$(firstword $(udp_test_executables)) ./$(lastword $(udp_test_executables))
