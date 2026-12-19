CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Isrc -std=c++17
LDLIBS = -l:libSDL2-2.0.so.0 -l:libcairo.so.2
CORE = src/engine.o src/campaign.o src/morale.o src/sight.o src/scenario.o src/ai.o
UI = src/editor.o src/app.o src/view.o
.PHONY: all clean test deb
all: jarnfront
%.o: %.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@
jarnfront: $(CORE) $(UI) src/main.o
sim: $(CORE) tests/sim.o
series-test: $(CORE) tests/series.o
balance: $(CORE) tests/balance.o
check: $(CORE) $(UI) tests/check.o
fog-test: $(CORE) $(UI) tests/fog.o
campaign-test: $(CORE) $(UI) tests/campaign.o
jarnfront check fog-test campaign-test:
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ $(LDLIBS) -o $@
sim balance series-test:
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $^ -o $@
test: jarnfront sim check fog-test campaign-test
	./check
	./fog-test
	./campaign-test
	./sim scenarios/*.front
	SDL_VIDEODRIVER=dummy ./jarnfront --smoke
deb: jarnfront
	sh packaging/deb.sh
clean:
	rm -f jarnfront sim check balance fog-test campaign-test series-test src/*.o src/*.d tests/*.o tests/*.d
-include $(wildcard src/*.d tests/*.d)
