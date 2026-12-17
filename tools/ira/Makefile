.POSIX:

CC = faber
CFLAGS = -O2 -fno-ansi -Ih

TARGET = bin/iracc
OBJS = cc/iracc.o

all: $(TARGET)

$(TARGET): $(OBJS)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(OBJS)

cc/iracc.o: cc/iracc.c h/iracc.h
	$(CC) $(CFLAGS) -c cc/iracc.c -o $@

clean:
	rm -rf bin
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
