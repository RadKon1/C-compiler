BUILD_DIR = build
TARGET_EXEC = $(BUILD_DIR)/mugen_c_compiler
TEST_FILE = ./test_files/test_file.c

.PHONY: all build clean run lex parse codegen

all: build

build:
	@cmake -B $(BUILD_DIR)
	@cmake --build $(BUILD_DIR)

# Domyślne uruchomienie (pełny proces)
run: build
	@./$(TARGET_EXEC) $(TEST_FILE)

# Uruchomienie tylko leksowania
lex: build
	@./$(TARGET_EXEC) --lex $(TEST_FILE)

# Uruchomienie tylko parsowania
parse: build
	@./$(TARGET_EXEC) --parse $(TEST_FILE)

# uruchomienie tacky
tacky: build
	@./$(TARGET_EXEC) --tacky $(TEST_FILE)

# Uruchomienie tylko generowania kodu
codegen: build
	@./$(TARGET_EXEC) --codegen $(TEST_FILE)

clean:
	rm -rf $(BUILD_DIR)
	rm -f default_output_file asm_file.s preprocessed_file.i
