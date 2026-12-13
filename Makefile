CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
COMMON_SRC = src/member.c src/membership.c src/workout.c src/reports.c src/fileio.c src/auth.c src/utils.c
CLI_SRC = src/main.c $(COMMON_SRC)
GUI_SRC = src/gui_main.c $(COMMON_SRC)
BIN_DIR = bin
DATA_DIR = data

ifeq ($(OS),Windows_NT)
    TARGET_CLI = $(BIN_DIR)/gym_tracker.exe
    TARGET_GUI = $(BIN_DIR)/gym_tracker_gui.exe
    GUI_FLAGS = -mwindows -lcomctl32 -lgdi32
    MKDIR = if not exist $(BIN_DIR) mkdir $(BIN_DIR) & if not exist $(DATA_DIR) mkdir $(DATA_DIR)
    TARGETS = $(TARGET_CLI) $(TARGET_GUI)
else
    TARGET_CLI = $(BIN_DIR)/gym_tracker
    TARGET_GUI =
    GUI_FLAGS =
    MKDIR = mkdir -p $(BIN_DIR) $(DATA_DIR)
    TARGETS = $(TARGET_CLI)
endif

.PHONY: all setup run run-cli clean

all: setup $(TARGETS)

setup:
	@$(MKDIR)

$(TARGET_CLI): $(CLI_SRC) | setup
	$(CC) $(CFLAGS) $(CLI_SRC) -o $@

ifeq ($(OS),Windows_NT)
$(TARGET_GUI): $(GUI_SRC) | setup
	$(CC) $(CFLAGS) $(GUI_SRC) $(GUI_FLAGS) -o $@
endif

run: run-cli

run-cli: $(TARGET_CLI)
	./$(TARGET_CLI)

clean:
ifeq ($(OS),Windows_NT)
	-del /Q /F $(BIN_DIR)\gym_tracker.exe $(BIN_DIR)\gym_tracker_gui.exe 2>NUL
else
	rm -f $(BIN_DIR)/gym_tracker
endif
