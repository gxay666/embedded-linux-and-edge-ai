CC:=gcc

file_io_all_test: file_io_all_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@
syscall_test: syscall_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@