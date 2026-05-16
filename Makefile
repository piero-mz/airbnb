# =====================================================
#  Makefile - Sistema de Analisis Airbnb (Avance 1)
# =====================================================

CXX      = g++
CXXFLAGS = -std=c++17 -Wall -O2 -Iinclude
SRC_DIR  = src
OBJ_DIR  = obj
BIN      = airbnb_avance1

SOURCES  = $(wildcard $(SRC_DIR)/*.cpp)
OBJECTS  = $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SOURCES))

all: $(BIN)

$(BIN): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR) $(BIN)

run: $(BIN)
	./$(BIN)

.PHONY: all clean run
