producer: producer.c
	$(CC) -o $@ $^
consumer: consumer.c
	$(CC) -o $@ $^
p_c_mq: producer consumer
pc_mq_clean:
	-rm ./producer ./consumer

.PHONY: p_c_mq pc_mq_clean