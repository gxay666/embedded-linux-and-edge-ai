#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
// 读操作：在读写锁的控制下，多个线程可以同时获得读锁。这些线程可以并发地读取
// 共享资源，但它们的存在阻止了写锁的授予。
// 写操作：如果至少有一个读操作持有读锁，写操作就无法获得写锁。写操作将会阻塞，
// 直到所有的读锁都被释放。
pthread_rwlock_t rwlock;
int shared_data = 0;
void *lock_reader(void *argv)
{
    pthread_rwlock_rdlock(&rwlock);
    printf("this is %s, value is %d\n", (char *)argv, shared_data);
    pthread_rwlock_unlock(&rwlock);
}
void *lock_writer(void *argv)
{
    pthread_rwlock_wrlock(&rwlock);
    int tmp = shared_data + 1;
    sleep(1);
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
    pthread_create(&writer2, NULL, lock_writer, "writer2");
    sleep(3);
    pthread_create(&reader1, NULL, lock_reader, "reader1");
    pthread_create(&reader2, NULL, lock_reader, "reader2");
    pthread_create(&reader3, NULL, lock_reader, "reader3");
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