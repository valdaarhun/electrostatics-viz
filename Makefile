SRC := main.cpp
BIN := viz
LIB := `pkg-config --libs sdl3`

CXXFLAGS := -Wall -std=c++23

.Phony: all
all: $(BIN)

$(BIN): $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIB)

.Phony: clean
clean:
	$(RM) $(BIN)

