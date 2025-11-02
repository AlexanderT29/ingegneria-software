# Makefile for Ex4 (E-commerce Simulation)

CC = g++
CFLAGS = -Wall -Wextra -std=c++11 -g
LDFLAGS = -lm # Link math library if needed (though not strictly for this version)
PROG = main

SRCS = main.cpp
OBJS = $(SRCS:.cpp=.o)

.PHONY: all clean

all: $(PROG)

$(PROG): $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(PROG) $(OBJS)

%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(PROG)