CXXFLAGS ?= -O2
WARNINGS = -Wall -Wextra
LDLIBS = -lncurses -lm
SANITIZERS = -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer

swallow: main.cpp
	$(CXX) $(CXXFLAGS) $(WARNINGS) main.cpp -o swallow $(LDLIBS)

run: swallow
	./swallow

# always rebuilds, so the normal and the debug binary do not get mixed up
debug:
	$(CXX) $(SANITIZERS) $(WARNINGS) main.cpp -o swallow $(LDLIBS)

clean:
	rm -rf swallow swallow.dSYM

.PHONY: run debug clean
