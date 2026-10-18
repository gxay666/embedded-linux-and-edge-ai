CC:=gcc

without_buf_test: without_buf_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@

line_buf_test: line_buf_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@

full_buf_test: full_buf_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@
full_buf_fflush_test: full_buf_fflush_test.c
	-$(CC) -o $@ $^
	-./$@
	-rm ./$@