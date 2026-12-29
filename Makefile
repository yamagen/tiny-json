CC = cc
CFLAGS = -Wall -Wextra -O2
SANFLAGS = -fsanitize=address -fno-omit-frame-pointer -g

TARGETS = tiny-json-test json-object-handler-test

.PHONY: all test clean

all: $(TARGETS)

tiny-json-test: test/test-tiny-json.c src/tiny-json.c src/tiny-json.h
	$(CC) $(CFLAGS) $(SANFLAGS) -Isrc -o $@ $(filter %.c,$^)

json-object-handler-test: test/test-json-object-handler.c src/json-object-handler.c src/json-object-handler.h src/tiny-json.c src/tiny-json.h
	$(CC) $(CFLAGS) $(SANFLAGS) -Isrc -o $@ $(filter %.c,$^)

test: $(TARGETS)
	./tiny-json-test
	./json-object-handler-test
	@echo SUCCESS

clean:
	rm -f $(TARGETS)
