ifeq ($(OS),Windows_NT)
CC := gcc
else
CC ?= cc
endif

CFLAGS ?=
CFLAGS += -Wall -Wextra -std=c11
CPPFLAGS += -MMD -MP -Iinclude
PKG_CONFIG ?= pkg-config

SRC_DIR := src
OBJ_DIR := build

ifeq ($(OS),Windows_NT)
TARGET := app.exe
DLL := glfw3.dll
else
TARGET := app.exe
endif

SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS := $(OBJS:.o=.d)

ifeq ($(OS),Windows_NT)
LDLIBS := -Llib -lglfw3 -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32
else ifeq ($(shell uname -s),Darwin)
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags glfw3 2>/dev/null)
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags cglm 2>/dev/null)
CPPFLAGS += -I/opt/homebrew/include -I/usr/local/include
LDLIBS := $(shell $(PKG_CONFIG) --libs glfw3 2>/dev/null)
LDLIBS += $(shell $(PKG_CONFIG) --libs cglm 2>/dev/null)
LDLIBS += -framework OpenGL -lm
else
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags glfw3 2>/dev/null)
CPPFLAGS += $(shell $(PKG_CONFIG) --cflags cglm 2>/dev/null)
LDLIBS := $(shell $(PKG_CONFIG) --libs glfw3 2>/dev/null)
LDLIBS += $(shell $(PKG_CONFIG) --libs cglm 2>/dev/null)
LDLIBS += -lglfw -lcglm -lGL -lm -ldl -lpthread
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS) $(DLL)
	$(CC) $(OBJS) -o $@ $(LDLIBS)

ifeq ($(OS),Windows_NT)
glfw3.dll: lib/glfw3.dll
	@copy /y lib\glfw3.dll glfw3.dll >nul
endif

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
ifeq ($(OS),Windows_NT)
	@if not exist "$(OBJ_DIR)" mkdir "$(OBJ_DIR)"
else
	@mkdir -p "$(OBJ_DIR)"
endif
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

run: all
ifeq ($(OS),Windows_NT)
	.\$(TARGET)
else
	./$(TARGET)
endif

clean:
ifeq ($(OS),Windows_NT)
	@if exist "$(OBJ_DIR)" rmdir /s /q "$(OBJ_DIR)"
	@if exist "$(TARGET)" del /q "$(TARGET)"
	@if exist "$(DLL)" del /q "$(DLL)"
else
	rm -rf "$(OBJ_DIR)"
	rm -f "$(TARGET)"
endif

-include $(DEPS)
