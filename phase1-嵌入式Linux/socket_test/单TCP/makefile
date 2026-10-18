CC:=gcc

.PHONY: single_conn single_conn_clean

single_conn_executables:=single_conn_server single_conn_client

single_conn_server: single_conn_server.c
	-$(CC) -o $@ $^
single_conn_client: single_conn_client.c
	-$(CC) -o $@ $^
single_conn: $(single_conn_executables)
single_conn_clean:
	-rm ./$(word 1, $(single_conn_executables)) ./$(word 2,$(single_conn_executables))