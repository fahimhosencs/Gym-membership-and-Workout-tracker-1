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
    GUI_LIBS = -mwindows -lcomctl32 -lgdi32 -lbcrypt
    CRYPTO_LIBS = -lbcrypt
    MKDIR = if not exist $(1) mkdir $(1)
    COPY = copy /Y
    RM = del /Q /F
    ALL_TARGETS = $(TARGET_CLI) $(TARGET_GUI)
else
    TARGET_CLI = gym_tracker
    TARGET_GUI = gym_tracker_gui
    GUI_LIBS =
    CRYPTO_LIBS = -lcrypto
    MKDIR = mkdir -p $(1)
    COPY = cp
    RM = rm -f
    # The GUI uses Win32 APIs and is intentionally Windows-only.
    ALL_TARGETS = $(TARGET_CLI)
endif

.PHONY: all setup run run-cli run-gui clean

all: setup $(ALL_TARGETS)

setup:
	@$(call MKDIR,$(BIN_DIR))
	@$(call MKDIR,$(DATA_DIR))

$(TARGET_CLI): $(CLI_SRC) | setup
	$(CC) $(CFLAGS) $(CLI_SRC) $(CRYPTO_LIBS) -o $@
	$(COPY) $@ $(BIN_DIR)/$@

ifeq ($(OS),Windows_NT)
$(TARGET_GUI): $(GUI_SRC) | setup
	$(CC) $(CFLAGS) $(GUI_SRC) $(GUI_LIBS) $(CRYPTO_LIBS) -o $@
	$(COPY) $@ $(BIN_DIR)/$@
endif

run: run-cli

run-cli: $(TARGET_CLI)
	./$(BIN_DIR)/$(TARGET_CLI)

ifeq ($(OS),Windows_NT)
run-gui: $(TARGET_GUI)
	./$(BIN_DIR)/$(TARGET_GUI)
else
run-gui:
	@echo "The Win32 GUI can only be built on Windows with MinGW-w64."
	@exit 1
endif

clean:
	$(RM) $(TARGET_CLI) $(TARGET_GUI)
	$(RM) $(BIN_DIR)/$(TARGET_CLI) $(BIN_DIR)/$(TARGET_GUI)
