CC = clang
CFLAGS = -std=c11 -g -O1 -Wall -Wextra -fsanitize=address,undefined \
	-fno-omit-frame-pointer -I../include -I../src
SRC = runner.c ../src/js_value.c ../src/js_parser.c ../src/js_eval.c \
	../src/js_builtin.c ../src/js_extra.c ../src/js_json.c ../src/js_regex.c
BIN = ../build/host/regression

.PHONY: all check
all: $(BIN)

$(BIN): $(SRC) ../include/js.h ../src/js_internal.h
	@mkdir -p $(dir $@)
	@echo "  HOSTCC   $@"
	@$(CC) $(CFLAGS) $(SRC) -o $@

check: $(BIN)
	@echo "  CHECK    LibJS"
	@$(BIN) regression.js
