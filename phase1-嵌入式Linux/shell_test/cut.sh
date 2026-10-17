#!/bin/bash
# 提取第 1 列（空格分隔）
cut -d " " -f 1 cut.txt

# 提取第 2、3 列
cut -d " " -f 2,3 cut.txt

# 配合 grep 使用
cat cut.txt | grep guan | cut -d " " -f 1

# 提取 PATH 的第二个值
echo $PATH | cut -d ":" -f 3

# 提取 IP 地址
ifconfig ens33 | grep netmask | cut -d "i" -f 2 | cut -d " " -f 2
