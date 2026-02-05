CC = gcc
CFLAGS = -Wall -Wextra -I./runtime

# Paths
SRC = src/clic_v0.c
RT = runtime/cli_rt.c
BIN = build/clic

all: $(BIN)

$(BIN): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(BIN)

# Test run: compile a cli file, then compile the resulting C
test: $(BIN)
	$(BIN) tests/syntax.cli > build/out.c
	$(CC) build/out.c $(RT) -I./runtime -o build/test_app
	./build/test_app

clean:
	rm -rf build/
