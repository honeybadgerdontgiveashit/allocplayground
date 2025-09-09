# allocator-playground Makefile

CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -pedantic
LDFLAGS ?=

INCLUDE := -Iinclude
SRC_DIR := src
OBJ_DIR := build

SRCS := $(SRC_DIR)/allocator.c \
        $(SRC_DIR)/viz.c \
        $(SRC_DIR)/demos.c \
        $(SRC_DIR)/repl.c  \
        $(SRC_DIR)/main.c

OBJS := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)

TARGET := alloc_playground

.PHONY: all clean run demo interactive

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

run: $(TARGET)
	./$(TARGET)

demo: $(TARGET)
	./$(TARGET) --demo 1 --delay 400

interactive: $(TARGET)
	./$(TARGET) --interactive

clean:
	rm -rf $(OBJ_DIR) $(TARGET) frames logs

