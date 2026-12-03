# 실행 파일 이름 (Windows용 .exe)
TARGET = program.exe
SRCS = main.c smm_object.c smm_database.c
OBJS = $(SRCS:.c=.o)
CC = gcc
CFLAGS = -g -Wall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

ifeq ($(OS),Windows_NT)
RM = del /Q /F
else
RM = rm -f
endif

clean:
	-$(RM) $(OBJS) $(TARGET)