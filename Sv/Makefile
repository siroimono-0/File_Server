CXX = g++
CXXFLAGS = -Wall -Wextra -O2 -std=c++17 -pthread
LDFLAGS = -pthread

TARGET = main

SRC = main.cpp \
      Cli_File.cpp \
      Sv_File.cpp

OBJ = $(SRC:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CXX) $(CXXFLAGS) $(OBJ) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

clean:
	rm -f $(OBJ) $(TARGET)

re: clean all

