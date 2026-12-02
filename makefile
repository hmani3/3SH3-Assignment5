CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = fs_indexed
OBJS = main.o fs_indexed.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c fs_indexed.h
	$(CC) $(CFLAGS) -c main.c

fs_indexed.o: fs_indexed.c fs_indexed.h
	$(CC) $(CFLAGS) -c fs_indexed.c

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)