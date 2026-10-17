#!/bin/bash
# 求和函数，仅输出计算结果
add() {
    echo $(( $1 + $2 ))
}

# 读取输入
read -p "请输入第一个整数：" num1
read -p "请输入第二个整数：" num2

# 接收函数返回的数值
result=$(add "$num1" "$num2")

echo "计算结果：$num1 + $num2 = $result"
