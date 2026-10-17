#!bin/bash


# awk [选项参数] '/pattern1/{action1} /pattern2/{action2}...'
# filename
# pattern：表示awk 在数据中查找的内容，就是匹配模式。
# action：在找到匹配内容时所执行的一系列命令。
# -F
# 指定输入文件的分隔符
# -v
# 赋值一个用户定义变量

#搜索passwd 文件以root 关键字开头的所有行，并输出该行的第7 列
awk -F : '/^root/{print $7}' passwd
#搜索passwd 文件以root 关键字开头的所有行，并输出该行的第1 列和第7 列
awk -F : '/^root/{print $1","$7}' passwd
#显示/etc/passwd 的第一列和第七列，以逗号分割，且在所有行前面添加列名user，shell 在最后一行添加"dahaige，/bin/zuishuai"
awk -F : 'BEGIN{print "user, shell"} {print $1","$7} END{print"dahaige,/bin/zuishuai"}' passwd