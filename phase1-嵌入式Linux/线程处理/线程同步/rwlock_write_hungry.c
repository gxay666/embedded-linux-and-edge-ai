#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
// ① 读操作可以并发执行，相互之间不必争抢锁，多个读操
// 作可以同时获得读锁；② 只要有一个线程持有读写锁，写操作就会被阻塞。我们在读操作
// 中加了 1s 休眠，只要有一个读线程获得锁，在 1s 内写操作是无法执行的，其它读操作就
// 可以有充足的时间执行，因此读操作就会连续发生，写操作必须等待所有读操作执行完毕
// 方可获得读写锁执行写操作。这就是使用读写锁时存在的潜在问题：写饥饿。
pthread_rwlock_t rwlock;
int shared_data = 0;
void *lock_reader(void *argv)
{
    pthread_rwlock_rdlock(&rwlock);
    printf("this is %s, value is %d\n", (char *)argv, shared_data);
    sleep(1);
    pthread_rwlock_unlock(&rwlock);
}
void *lock_writer(void *argv)
{
    pthread_rwlock_wrlock(&rwlock);
    int tmp = shared_data + 1;
    shared_data = tmp;
    printf("this is %s, shared_data++\n", (char *)argv);
    pthread_rwlock_unlock(&rwlock);
}
int main()
{
    pthread_rwlock_init(&rwlock, NULL);
    pthread_t writer1, writer2, reader1, reader2, reader3, reader4,
        reader5, reader6;
    pthread_create(&writer1, NULL, lock_writer, "writer1");
    pthread_create(&reader1, NULL, lock_reader, "reader1");
    pthread_create(&reader2, NULL, lock_reader, "reader2");
    pthread_create(&reader3, NULL, lock_reader, "reader3");
    pthread_create(&writer2, NULL, lock_writer, "writer2");
    pthread_create(&reader4, NULL, lock_reader, "reader4");
    pthread_create(&reader5, NULL, lock_reader, "reader5");
    pthread_create(&reader6, NULL, lock_reader, "reader6");
    pthread_join(writer1, NULL);
    pthread_join(writer2, NULL);
    pthread_join(reader1, NULL);
    pthread_join(reader2, NULL);
    pthread_join(reader3, NULL);
    pthread_join(reader4, NULL);
    pthread_join(reader5, NULL);
    pthread_join(reader6, NULL);
    pthread_rwlock_destroy(&rwlock);
}