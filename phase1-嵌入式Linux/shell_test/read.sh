#!/bin/bash

read -t 7 -p "Enter your name in 7 seconds: " NAME # -t 7表示7秒内输入，
                                                   #否则超时退出 -p表示提示信息
echo $NAME
