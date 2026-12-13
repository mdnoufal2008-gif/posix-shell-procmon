CC=gcc
CFLAGS=-Wall -Wextra -std=c11 -O2
OUT=nsh

all:$(OUT)

$(OUT):shell.c
	$(CC) $(CFLAGS) -o$(OUT) shell.c

clean:
	rm -f $(OUT)
