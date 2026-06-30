CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -I./src
DEBUG_FLAGS = -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -DDEBUG -I./src

SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin
TARGET = $(BIN_DIR)/graphforge
TEST_TARGET = $(BIN_DIR)/graphforge_tests

SRC = $(filter-out $(SRC_DIR)/main.cpp,$(wildcard $(SRC_DIR)/*/*.cpp))
APP_SRC = $(SRC) $(SRC_DIR)/main.cpp
APP_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(APP_SRC))
LIB_OBJ = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRC))
TEST_SRC = tests/run_tests.cpp
TEST_INCLUDES = $(wildcard tests/test_*.cpp)
TEST_OBJ = $(BUILD_DIR)/tests/run_tests.o

.PHONY: all debug test clean run examples dirs

all: $(TARGET)

dirs:
	@mkdir -p $(BIN_DIR) $(BUILD_DIR)/core $(BUILD_DIR)/storage $(BUILD_DIR)/query $(BUILD_DIR)/algo $(BUILD_DIR)/tests

$(TARGET): dirs $(APP_OBJ)
	$(CXX) $(CXXFLAGS) $(APP_OBJ) -o $(TARGET)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_OBJ): $(TEST_SRC) $(TEST_INCLUDES)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_TARGET): dirs $(LIB_OBJ) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $(LIB_OBJ) $(TEST_OBJ) -o $(TEST_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

debug: clean dirs
	$(CXX) $(DEBUG_FLAGS) $(APP_SRC) -o $(TARGET)
	$(CXX) $(DEBUG_FLAGS) $(SRC) $(TEST_SRC) -o $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(TARGET)
	./$(TARGET)

examples: $(TARGET)
	./$(TARGET) examples/social_network.gql
	./$(TARGET) examples/movie_database.gql
	./$(TARGET) examples/road_network.gql

clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
