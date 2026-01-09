CC = gcc
CXX = g++
CFLAGS = -Wall -Wextra -g -Iinclude -I../common/include
LDFLAGS = -lpthread

# 源文件
SRCS = src/main.c src/server.c src/thread_pool.c src/user_manager.c src/game.c src/persistence.c src/room.c src/skill_system.c src/quest_system.c

# 目标文件
OBJS = $(SRCS:.c=.o)

# 可执行文件
TARGET = bin/server

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf bin
