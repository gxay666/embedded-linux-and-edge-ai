CC:=gcc

.PHONY: multi_conn_threads multi_conn_threads_clean multi_conn_processes
	multi_conn_processes_clean

multi_conn_threads_executables:=multi_conn_threads_server multi_conn_threads_client

multi_conn_threads_server: multi_conn_threads_server.c
	-$(CC) -o $@ $^
multi_conn_threads_client: multi_conn_threads_client.c
	-$(CC) -o $@ $^
multi_conn_threads: $(multi_conn_threads_executables)
multi_conn_threads_clean:
	-rm ./$(firstword $(multi_conn_threads_executables)) ./$(lastword $(multi_conn_threads_executables))

multi_conn_processes_executables:=multi_conn_processes_server multi_conn_processes_client
multi_conn_processes_server: multi_conn_processes_server.c
	-$(CC) -o $@ $^
multi_conn_processes_client: multi_conn_processes_client.c
	-$(CC) -o $@ $^
multi_conn_processes: $(multi_conn_processes_executables)
multi_conn_processes_clean:
	-rm ./$(word 1, $(multi_conn_processes_executables)) ./$(word 2,$(multi_conn_processes_executables))