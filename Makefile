# 简单的演示程序Makefile
CC = gcc
CFLAGS = -Wall -O2 -std=c99
LDFLAGS = -lm

# 演示程序
demo: demo_main.c
	$(CC) $(CFLAGS) demo_main.c -o demo $(LDFLAGS)
	@echo "演示程序编译完成！"
	@echo "运行: ./demo"

# 清理
clean:
	rm -f demo

# 运行演示
run: demo
	./demo

.PHONY: clean run

