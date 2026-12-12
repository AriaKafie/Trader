.PHONY: all debug clean

CXX = g++
FLAGS = -std=c++14 -O3 -Wall
DEBUGFLAGS = -g -O0

SOURCES = bench.cpp config.cpp debug.cpp endian.cpp main.cpp market_listener.cpp order_sender.cpp server.cpp tcp.cpp trader.cpp vwap.cpp

OBJECTS = $(SOURCES:.cpp=.o)
DEPS = $(OBJECTS:.o=.d)

all: trader

debug: debug.out

trader: $(OBJECTS)
	$(CXX) $(FLAGS) $^ -o $@

debug.out: $(OBJECTS:.o=.debug.o)
	$(CXX) $(FLAGS) $(DEBUGFLAGS) $^ -o $@

%.o: %.cpp
	$(CXX) $(FLAGS) -MMD -MP -c $< -o $@

%.debug.o: %.cpp
	$(CXX) $(FLAGS) $(DEBUGFLAGS) -MMD -MP -c $< -o $@

clean:
	rm -f *.o *.d *.debug.o *.debug.d trader debug.out *~

-include $(DEPS) $(OBJECTS:.o=.debug.d)
