/**
* @file API.c
* @brief 本目录例程涉及的 C 标准库缓冲 API 速查，按 man-page 风格记录
*        setvbuf（设置缓冲区模式）与 fflush（刷新流）的函数签名、参数、
*        返回值以及 _IOFBF / _IOLBF / _IONBF 三种缓冲模式的语义。
*
* @note 本文件只作 API 参考，不参与编译（makefile 中没有对应目标）。
*/
#include <stdio.h>
/**
* @brief 设置文件流的缓冲模式
*
* @param stream 要设置的文件流，可以是输入缓冲流也可以是输出缓冲流
* @param buf 指向缓冲区的指针，这个参数为NULL 则自动分配缓冲区。
* @param mode 缓冲区模式
*
_IOFBF：全缓冲，数据会存储在缓冲区中直到缓冲区满。
*
_IOLBF：行缓冲，数据会存储在缓冲区中直到碰到换行符或缓冲区满。
*
_IONBF：无缓冲，输出操作将直接从调用进程到目标设备，不经过缓冲区。
* @param size 缓冲区大小，以字节为单位。size 为0 时，
*
如果buf 为NULL，则标准C 库将为该文件流自动分配一个默认大小的缓冲区
*
如果buf 不为NULL，将size 设置为0 不合逻辑，行为是未定义的
* @return int 成功返回0，失败返回非零值
*/
int setvbuf(FILE *stream, char *buf, int mode, size_t size);

#include <stdio.h>
/**
* @brief 刷新一个流，如果是输出流，强制将用户空间所有缓冲的数据输出到下游设备
或目标文件
*
如果是输入流，若是与可寻址文件关联的输入流（不包含管道和
终端），丢弃缓冲区未被应用消费的数据
*
对管道和终端关联的输入流执行fflush()通常
不会有任何效果
*
fflush() 主要是用来处理输出流的
* @param stream 待刷新的数据流，如果为NULL，则刷新所有打开的输出流。
* @return int 成功返回0.失败返回EOF，并设置errno
*/
int fflush(FILE *stream);