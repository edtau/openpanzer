CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Isrc -std=c++17
LDLIBS = -l:libSDL2-2.0.so.0 -l:libcairo.so.2
CORE = src/engine.cpp src/sight.cpp src/scenario.cpp src/ai.cpp
UI = src/editor.cpp src/app.cpp src/view.cpp
HEADERS = $(wildcard src/*.hpp)
.PHONY: all clean test deb
all: jarnfront
jarnfront: $(CORE) $(UI) src/main.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) $(LDLIBS) -o $@
sim: $(CORE) tests/sim.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) -o $@
check: $(CORE) $(UI) tests/check.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) $(LDLIBS) -o $@
test: jarnfront sim check fog-test
	./check
	./fog-test
	./sim scenarios/*.front
	SDL_VIDEODRIVER=dummy ./jarnfront --smoke
deb: jarnfront
	sh packaging/deb.sh
clean:
	rm -f jarnfront sim check balance fog-test
balance: $(CORE) tests/balance.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) -o $@
fog-test: $(CORE) $(UI) tests/fog.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(filter %.cpp,$^) $(LDLIBS) -o $@
