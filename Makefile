# Advanced CPU Scheduling & Process Manager
# Makefile for Linux (Ubuntu)
#
# Build targets:
#   make          - Build the main executable
#   make all      - Build everything including tests
#   make run      - Build and run the program
#   make test     - Build and run tests
#   make clean    - Remove all build artifacts
#   make debug    - Build with extra debugging
#
# Author: CPU Scheduler Project
# License: Educational Use

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude -pthread
LDFLAGS = -pthread -lrt

# Enable message queue support (optional)
# Uncomment the following line to enable POSIX message queues
# CFLAGS += -DENABLE_MESSAGE_QUEUE=1

# Directories
SRC_DIR = src
INC_DIR = include
BIN_DIR = bin
OBJ_DIR = obj
TEST_DIR = tests

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SOURCES))

# Test files
TEST_SOURCES = $(wildcard $(TEST_DIR)/*.c)
TEST_OBJECTS = $(patsubst $(TEST_DIR)/%.c,$(OBJ_DIR)/test_%.o,$(TEST_SOURCES))

# Main objects (excluding main.c for tests)
MAIN_OBJECTS = $(filter-out $(OBJ_DIR)/main.o,$(OBJECTS))

# Executable names
EXECUTABLE = $(BIN_DIR)/cpu_scheduler
TEST_EXECUTABLE = $(BIN_DIR)/test_scheduler

# Default target
.PHONY: all
all: $(EXECUTABLE) $(TEST_EXECUTABLE)

# Create directories
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

# Build main executable
$(EXECUTABLE): $(BIN_DIR) $(OBJ_DIR) $(OBJECTS)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)
	@echo "Build complete: $@"

# Build test executable
$(TEST_EXECUTABLE): $(BIN_DIR) $(OBJ_DIR) $(MAIN_OBJECTS) $(OBJ_DIR)/test_scheduler.o
	$(CC) $(MAIN_OBJECTS) $(OBJ_DIR)/test_scheduler.o -o $@ $(LDFLAGS)
	@echo "Test build complete: $@"

# Compile source files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Compile test files
$(OBJ_DIR)/test_%.o: $(TEST_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Run the program
.PHONY: run
run: $(EXECUTABLE)
	@echo "Running CPU Scheduler..."
	@echo ""
	./$(EXECUTABLE)

# Run tests
.PHONY: test
test: $(TEST_EXECUTABLE)
	@echo "Running tests..."
	@echo ""
	./$(TEST_EXECUTABLE)

# Run with sample scenario
.PHONY: demo
demo: $(EXECUTABLE)
	@echo "Running demo with FCFS..."
	./$(EXECUTABLE) --scenario examples/sample1.csv --algorithm fcfs

# Debug build with extra flags
.PHONY: debug
debug: CFLAGS += -DDEBUG -O0
debug: clean $(EXECUTABLE)
	@echo "Debug build complete"

# Release build with optimizations
.PHONY: release
release: CFLAGS = -Wall -O2 -Iinclude -pthread -DNDEBUG
release: clean $(EXECUTABLE)
	@echo "Release build complete"

# Clean build artifacts
.PHONY: clean
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)
	@echo "Clean complete"

# Clean shared memory and semaphores (useful after crashes)
.PHONY: clean-ipc
clean-ipc:
	@echo "Cleaning IPC resources..."
	-rm -f /dev/shm/cpu_scheduler_*
	-rm -f /dev/shm/sem.cpu_scheduler_*
	-rm -f /dev/shm/sem.proc_sem_*
	@echo "IPC cleanup complete"

# Install (copy to /usr/local/bin)
.PHONY: install
install: $(EXECUTABLE)
	sudo cp $(EXECUTABLE) /usr/local/bin/cpu_scheduler
	@echo "Installed to /usr/local/bin/cpu_scheduler"

# Uninstall
.PHONY: uninstall
uninstall:
	sudo rm -f /usr/local/bin/cpu_scheduler
	@echo "Uninstalled"

# Help
.PHONY: help
help:
	@echo "CPU Scheduler Makefile"
	@echo ""
	@echo "Targets:"
	@echo "  make          - Build the main executable"
	@echo "  make all      - Build everything including tests"
	@echo "  make run      - Build and run the program"
	@echo "  make test     - Build and run tests"
	@echo "  make demo     - Run with sample scenario"
	@echo "  make debug    - Build with debugging enabled"
	@echo "  make release  - Build optimized release version"
	@echo "  make clean    - Remove build artifacts"
	@echo "  make clean-ipc- Clean shared memory resources"
	@echo "  make install  - Install to /usr/local/bin"
	@echo "  make help     - Show this help message"

# Dependencies (auto-generated would be better, but this works for small projects)
$(OBJ_DIR)/main.o: $(SRC_DIR)/main.c $(INC_DIR)/process.h $(INC_DIR)/process_table.h $(INC_DIR)/scheduler.h $(INC_DIR)/ipc.h $(INC_DIR)/ui.h $(INC_DIR)/metrics.h
$(OBJ_DIR)/process.o: $(SRC_DIR)/process.c $(INC_DIR)/process.h
$(OBJ_DIR)/process_table.o: $(SRC_DIR)/process_table.c $(INC_DIR)/process_table.h $(INC_DIR)/process.h $(INC_DIR)/ipc.h
$(OBJ_DIR)/scheduler.o: $(SRC_DIR)/scheduler.c $(INC_DIR)/scheduler.h $(INC_DIR)/process_table.h $(INC_DIR)/metrics.h
$(OBJ_DIR)/fcfs.o: $(SRC_DIR)/fcfs.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/sjf.o: $(SRC_DIR)/sjf.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/priority.o: $(SRC_DIR)/priority.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/rr.o: $(SRC_DIR)/rr.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/mlq.o: $(SRC_DIR)/mlq.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/mlfq.o: $(SRC_DIR)/mlfq.c $(INC_DIR)/scheduler.h
$(OBJ_DIR)/compare.o: $(SRC_DIR)/compare.c $(INC_DIR)/compare.h $(INC_DIR)/scheduler.h $(INC_DIR)/process_table.h
$(OBJ_DIR)/ipc.o: $(SRC_DIR)/ipc.c $(INC_DIR)/ipc.h
$(OBJ_DIR)/ui.o: $(SRC_DIR)/ui.c $(INC_DIR)/ui.h $(INC_DIR)/scheduler.h $(INC_DIR)/process_table.h $(INC_DIR)/compare.h
$(OBJ_DIR)/metrics.o: $(SRC_DIR)/metrics.c $(INC_DIR)/metrics.h $(INC_DIR)/process.h
$(OBJ_DIR)/test_scheduler.o: $(TEST_DIR)/test_scheduler.c $(INC_DIR)/process.h $(INC_DIR)/process_table.h $(INC_DIR)/scheduler.h


