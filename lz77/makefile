CXX = clang++
CXXFLAGS = -Wall -Wextra -pedantic

zoup : main.cpp
	$(CXX) $(CXXFLAGS) -O2 main.cpp -o zoup

debug : main.cpp
	$(CXX) $(CXXFLAGS) -g -O1 -fno-omit-frame-pointer -fsanitize=address,undefined main.cpp -o zoup_debug

clean :
	rm -f zoup zoup_debug

.PHONY : clean
