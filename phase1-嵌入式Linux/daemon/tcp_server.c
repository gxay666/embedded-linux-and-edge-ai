/**
* @file tcp_server.c
* @brief 演示由 systemd 托管的 TCP echo 服务：创建 SOCK_STREAM 套接字并 bind 到
*        0.0.0.0:6666，listen 后循环 accept，把客户端发来的数据原样回写；
*        收到 SIGTERM/SIGINT 时置 g_stop 标志，退出 accept 循环并关闭监听套接字。
*        本程序不调用 daemon()/setsid()，保持前台运行，守护化、日志收集与异常
*        重启交给 systemd（Type=simple）。
*
* 编译运行：
*   make
*   ./tcp_server
*   另开终端测试：printf 'hello\n' | nc -q1 127.0.0.1 6666
*
* 预期输出（stderr）：
*   listening on 0.0.0.0:6666
*   graceful shutdown                  <- 收到 SIGTERM/SIGINT 后

*sudo install -m 755 tcp-echo /opt/tcp-echo/tcp-echo
sudo systemctl daemon-reload
sudo systemctl enable --now tcp-echo

systemctl status tcp-echo                 # 应为 active (running)
journalctl -u tcp-echo -f                 # 另开一个终端看日志

# 验证崩溃自动重启：kill 掉主进程，3 秒后应自动拉起，PID 变化
sudo systemctl kill -s SIGKILL tcp-echo
sleep 4 && systemctl status tcp-echo

# 验证优雅停止：程序应打印 graceful shutdown
sudo systemctl stop tcp-echo

# 验证开机自启
sudo reboot

* @note SO_REUSEADDR 避免服务重启时 TIME_WAIT 导致 bind 失败；accept 后串行
*       处理单个连接（读到 EOF 再 accept 下一个），不支持并发，需要并发可改用
*       线程池或 epoll；SIGPIPE 设为 SIG_IGN，防止向已关闭连接 write 时进程
*       被终止。
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>

static volatile sig_atomic_t g_stop = 0;

static void on_term(int sig) { (void)sig; g_stop = 1; }

int main(void)
{
    /* 只需处理"优雅退出"，不需要 fork / setsid / 重定向 */
    struct sigaction sa = { .sa_handler = on_term };
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGINT,  &sa, NULL);
    signal(SIGPIPE, SIG_IGN);          /* 写已关闭的连接不要杀进程 */

    int lfd = socket(AF_INET, SOCK_STREAM, 0);
    int on = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port   = htons(6666),
        .sin_addr.s_addr = htonl(INADDR_ANY),
    };
    if (bind(lfd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind");
        return 1;                       /* 非 0 退出 → systemd 按 Restart 策略处理 */
    }
    listen(lfd, 128);
    fprintf(stderr, "listening on 0.0.0.0:6666\n");

    while (!g_stop) {
        int cfd = accept(lfd, NULL, NULL);
        if (cfd < 0) continue;
        /* 单连接处理；要并发就起线程池，或干脆改成 epoll（见 7.2） */
        char buf[1024];
        ssize_t n;
        while ((n = read(cfd, buf, sizeof buf)) > 0)
            write(cfd, buf, n);
        close(cfd);
    }
    close(lfd);
    fprintf(stderr, "graceful shutdown\n");
    return 0;
}