# Makefile for Ex5 (E-commerce Optimization)

CC = g++
CFLAGS = -Wall -Wextra -std=c++11 -g
LDFLAGS = -lm # Link math library if needed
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