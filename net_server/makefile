# =========================
# Configuración
# =========================

TARGET := net_server
CXX    := g++
SRC_DIR := .
OBJ_DIR := obj

CXXFLAGS := -std=c++20 -Wall -Wextra -Wpedantic -O2
INCLUDES := -I. -Ishared_net -Ishared_physics

# Buscar todos los .cpp automáticamente
SRCS := $(shell find $(SRC_DIR) -name "*.cpp")
OBJS := $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(SRCS))

# =========================
# Reglas
# =========================

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET)

$(OBJ_DIR)/%.o: %.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

.PHONY: all clean run
