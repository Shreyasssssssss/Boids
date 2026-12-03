CC := gcc
CFLAGS := -Wall -Wextra -std=c11 -Iinclude
CPPFLAGS := -MMD -MP -Icglm/include

SRC_DIR := src
OBJ_DIR := build

ifeq ($(OS), Windows_NT)
TARGET := app.exe
else
TARGET := app
endif

SRCS := $(SRC_DIR)/main.c $(SRC_DIR)/glad.c $(SRC_DIR)/boids.c
OBJS := $(OBJ_DIR)/main.o $(OBJ_DIR)/glad.o $(OBJ_DIR)/boids.o
DEPS := $(OBJS:.o=.d)

ifeq ($(OS), Windows_NT)
LDLIBS := -Llib -lglfw3 -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32
DLL := glfw3.dll
else ifeq ($(shell uname -s), Darwin)
CFLAGS += ($(shell pkg-config --cflags glfw3) -I$(shell brew --prefix)/include)
LDLIBS := $(shell pkg-config --libs glfw3) -framework OpenGL -lm
else
LDLIBS := -lglfw -lGl -lm -ldl -lpthread
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS) $(DLL)
	$(CC) $(OBJS) -o $@ $(LDLIBS)

ifeq ($(OS), Windows_NT)
glfw3.dll: lib/glfw3.dll
	@copy /y lib\glfw3.dll glfw3.dll >nul
endif

$(OBJ_DIR)/main.o: $(SRC_DIR)/main.c
	mkdir -p "$(OBJ_DIR)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJ_DIR)/glad.o: $(SRC_DIR)/glad.c
	mkdir -p "$(OBJ_DIR)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJ_DIR)/boids.o: $(SRC_DIR)/boids.c
	mkdir -p "$(OBJ_DIR)"
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

run: all
ifeq ($(OS), Windows_NT)
	.\$(TARGET)
else
	./$(TARGET)
endif

clean:
ifeq ($(OS), Windows_NT)
	@if exist "$(OBJ_DIR)" rmdir /s /q "$(OBJ_DIR)"
	@if exist "$(TARGET)" del /q "$(TARGET)"
	@if exist "glfw3.dll" del /q "glfw3.dll"
else
	rm -rf "$(OBJ_DIR)"
	rm -f "$(TARGET)"
endif

-include $(DEPS)
