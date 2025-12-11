CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I/mingw64/include
LDFLAGS = -L/mingw64/lib
LIBS = -lsfml-graphics -lsfml-window -lsfml-system

SRC = src/main.cpp src/Game.cpp
OBJ = $(SRC:.cpp=.o)
TARGET = build/burgertime

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(OBJ) -o $(TARGET) $(LDFLAGS) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ) $(TARGET)
