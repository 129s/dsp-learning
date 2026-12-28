CC      := tcc
CFLAGS  := -Wall -Wextra -g
LDLIBS  := -lraylib -lm
TARGET  := main
SRC     := main.c

.PHONY: build run clean

build: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $< $(LDLIBS) -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
