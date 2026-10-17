#!/bin/bash
# 计算 1~100 的和
sum=0
i=1
while [ $i -le 100 ]; do
    sum=$[$sum+$i]
    i=$[$i+1]
done
echo $sum                    # 输出: 5050
