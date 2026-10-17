CC:=gcc

perror_test: perror_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@

errno_test: errno_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@
unnamed_pipe_test: unnamed_pipe_test.c
	-$(CC) -o $@ $<
	-./$@ "test"
	-rm ./$@