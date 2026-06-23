CC = gcc
CXX = g++
CFLAGS = -g -Wall
CXXFLAGS = -std=c++17 -g -Wall
SANFLAGS = -fsanitize=address,undefined -fno-omit-frame-pointer

TARGETS = crash.exe sanitizer_demo.exe

all: $(TARGETS)

crash.exe: crash.c
	$(CC) $(CFLAGS) crash.c -o crash.exe

sanitizer_demo.exe: sanitizer_demo.cpp
	$(CXX) $(CXXFLAGS) $(SANFLAGS) sanitizer_demo.cpp -o sanitizer_demo.exe $(SANFLAGS)

clean:
	del /Q $(TARGETS) *.o 2>NUL || rm -f $(TARGETS) *.o
