CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = pitwall
SRC = $(wildcard src/*.c)

ifeq ($(OS),Windows_NT)
WINLIBS_GCC = $(firstword $(wildcard C:/Users/*/AppData/Local/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe/mingw64/bin/gcc.exe))
CC = $(if $(WINLIBS_GCC),$(WINLIBS_GCC),gcc)
RM = del /Q /F
TARGET_BIN = $(TARGET).exe
else
CC = gcc
RM = rm -f
TARGET_BIN = $(TARGET)
endif

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

# tudo menos o main.c, que tem o seu proprio main
LIB = $(filter-out src/main.c,$(SRC))

test: tests/test_corrida.c $(LIB)
	$(CC) $(CFLAGS) -Isrc -o pitwall_test tests/test_corrida.c $(LIB)
	./pitwall_test

clean:
	-$(RM) $(TARGET) $(TARGET_BIN) *.o src\*.o src/*.o
