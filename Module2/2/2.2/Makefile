CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic -g
AR = ar
ARFLAGS = rc

SRC_DIR = ./src

FUNCTIONS_DIR = $(SRC_DIR)/functions

CORE_BASE = 2_2_core
TARGET = 2_2_app
FUNCTIONS_BASE = additive multiplicative

FUNCTIONS_LIB = $(FUNCTIONS_BASE:%=lib%.so)

CORE_LIB = lib$(CORE_BASE).a
CORE_SRC = $(filter-out $(SRC_DIR)/main.c $(FUNCTIONS_DIR)/%, $(wildcard $(SRC_DIR)/**/*.c))
CORE_OBJ = $(CORE_SRC:.c=.o)

MAIN_OBJ = $(SRC_DIR)/main.o

.PHONY: run rebuild clean build functions release tidy

run: build
	./$(TARGET)

release:
	$(MAKE) rebuild
	$(MAKE) tidy

rebuild: clean build

build: $(TARGET) functions

$(TARGET): $(MAIN_OBJ) $(CORE_LIB)
	$(CC) $< -L. -l$(CORE_BASE) -ldl -o $@

# Core: static library

$(CORE_LIB): $(CORE_OBJ)
	$(AR) $(ARFLAGS) $@ $^

# Functions: shared library

functions: $(FUNCTIONS_LIB)

lib%.so: CFLAGS += -fPIC

lib%.so: $(FUNCTIONS_DIR)/%.o
	$(CC) $(CFLAGS) -shared $^ -o $@

# Common rules

%.o: %.c
	$(CC) $(CFLAGS) -I$(SRC_DIR) -c $< -o $@

clean: tidy
	rm -f $(TARGET)
	rm -f $(FUNCTIONS_LIB)

tidy:
	rm -f $(MAIN_OBJ)
	rm -f $(CORE_LIB)
	rm -f $(CORE_OBJ)
	rm -f $(FUNCTIONS_LIB:lib%.so=$(FUNCTIONS_DIR)/%.o)
