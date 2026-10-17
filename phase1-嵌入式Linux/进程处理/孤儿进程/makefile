CC:=gcc
erlou_block: erlou_block.c
	-$(CC) -o $@ $^
orphan_process_test: orphan_process_test.c erlou_block
	-$(CC) -o $@ $<
	-./$@
	-rm ./$@ ./$(word 2, $^)