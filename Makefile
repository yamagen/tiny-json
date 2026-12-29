CC = cc
CFLAGS = -Wall -Wextra -O2
SANFLAGS = -fsanitize=address -fno-omit-frame-pointer -g

TARGETS = test-tiny-json test-json-object-handler

.PHONY: all test clean

all: $(TARGETS)

test-tiny-json: test/test-tiny-json.c src/tiny-json.c src/tiny-json.h
	$(CC) $(CFLAGS) $(SANFLAGS) -Isrc -o $@ $(filter %.c,$^)

test-json-object-handler: test/test-json-object-handler.c src/json-object-handler.c src/json-object-handler.h src/tiny-json.c src/tiny-json.h
	$(CC) $(CFLAGS) $(SANFLAGS) -Isrc -o $@ $(filter %.c,$^)

test: $(TARGETS)
	./test-tiny-json
	./test-json-object-handler
	@echo SUCCESS

clean:
	rm -f $(TARGETS)
