CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
COMMON_SRC = src/member.c src/membership.c src/workout.c src/reports.c src/fileio.c src/auth.c src/utils.c
CLI_SRC = src/main.c $(COMMON_SRC)
GUI_SRC = src/gui_main.c $(COMMON_SRC)
BIN_DIR = bin
DATA_DIR = data

ifeq ($(OS),Windows_NT)
    TARGET_CLI = gym_tracker.exe
    TARGET_GUI = gym_tracker_gui.exe
    GUI_LIBS = -mwindows -lcomctl32 -lgdi32
    MKDIR = if not exist $(1) mkdir $(1)
    RM = del /Q /F
else
    TARGET_CLI = gym_tracker
    TARGET_GUI = gym_tracker_gui
    GUI_LIBS = 
    MKDIR = mkdir -p $(1)
    RM = rm -f
endif

all: setup $(TARGET_CLI) $(TARGET_GUI)

setup:
	@$(call MKDIR, $(BIN_DIR))
	@$(call MKDIR, $(DATA_DIR))

$(TARGET_CLI): $(CLI_SRC)
	$(CC) $(CFLAGS) $(CLI_SRC) -o $(TARGET_CLI)
	@copy /Y $(TARGET_CLI) $(BIN_DIR)\$(TARGET_CLI) >nul 2>&1 || true

$(TARGET_GUI): $(GUI_SRC)
	$(CC) $(CFLAGS) $(GUI_SRC) $(GUI_LIBS) -o $(TARGET_GUI)
	@copy /Y $(TARGET_GUI) $(BIN_DIR)\$(TARGET_GUI) >nul 2>&1 || true

run: $(TARGET_GUI)
	./$(TARGET_GUI)

run-cli: $(TARGET_CLI)
	./$(TARGET_CLI)

clean:
	$(RM) $(TARGET_CLI) $(TARGET_GUI)
