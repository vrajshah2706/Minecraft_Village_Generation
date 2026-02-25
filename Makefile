.default: all

all: gen-village

clean:
	rm -f gen-village *.o

gen-village: main.o task_a.o task_b.o task_c.o paths.o plots. utils.o
	g++ -Wall -Werror -std=c++17 -g -O -o $@ $^ -lmcpp

%.o: %.cpp
	g++ -Wall -Werror -std=c++17 -g -O -c $^
