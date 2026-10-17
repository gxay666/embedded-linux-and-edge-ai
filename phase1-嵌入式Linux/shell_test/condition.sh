#!/bin/bash

# 条件判断

# ---------- test / [ ] 数值比较 ----------
[ 22 -lt 23 ]           # 22 < 23，返回 0（真）
echo $?

test 23 -lt 22          # 返回 1（假）
echo $?

# ---------- 文件测试 ----------
[ -w helloworld.sh ]    # 文件是否可写
echo $?

[ -r helloworld.sh ]    # 文件是否可读
echo $?

# ---------- 字符串测试 + && / || ----------
[ atguigu ] && echo OK || echo notOK    # 输出 OK
[ "" ] && echo OK || echo notOK         # 输出 notOK

# ---------- if / elif / else ----------
if [ $# -eq 0 ]; then
    echo '请输入年龄'
elif [ $1 -lt 18 ]; then
    echo '未成年人'
elif [ $1 -lt 60 ]; then
    echo '成年人'
else
    echo '老年人'
fi

# ---------- case ----------
case $1 in
    "1")
        echo "banzhang"
        ;;
    "2")
        echo "cls"
        ;;
    *)
        echo "renyao"
        ;;
esac
