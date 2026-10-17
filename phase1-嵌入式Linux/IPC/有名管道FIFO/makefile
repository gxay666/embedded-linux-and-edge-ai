.PHONY: named_fifo named_fifo_clean

CC:= gcc

fifo_write: fifo_write.c
	$(CC) -o $@ $<
fifo_read: fifo_read.c
	$(CC) -o $@ $<
named_fifo: fifo_write fifo_read
named_fifo_clean:
	-rm ./fifo_write ./fifo_read