CXX = g++
CXXFLAGS = -O3 -Wall
TARGET = d_osc
SRCS = main.cpp params.cpp physics.cpp render.cpp input.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) -lm

clean:
	rm -f $(TARGET)
