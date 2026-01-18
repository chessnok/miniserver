# Makefile for HTTP Web-server Library
# Uses automatic dependency generation and incremental builds

CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11 -I./src -I./src/include
LDFLAGS = -lcjson -lpthread

# Installation directories
PREFIX ?= /usr/local
INCLUDE_DIR = $(PREFIX)/include/httpserver
LIB_DIR = $(PREFIX)/lib
PKGCONFIG_DIR = $(PREFIX)/lib/pkgconfig

# Directories
SRC_DIR = src
TEST_DIR = tests
BUILD_DIR = build
OBJ_DIR = $(BUILD_DIR)/obj
TEST_OBJ_DIR = $(BUILD_DIR)/test_obj

# Source files
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o)
DEPS = $(OBJS:.o=.d)

# Test files
TEST_SRCS = $(wildcard $(TEST_DIR)/*.c)
TEST_TARGETS = $(TEST_SRCS:$(TEST_DIR)/%.c=$(BUILD_DIR)/%)


# Default target
all: $(BUILD_DIR)/libhttpserver.a

# Create directories
# Note: These should be created by the user, not by sudo
$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(TEST_OBJ_DIR):
	mkdir -p $(TEST_OBJ_DIR)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Build object files with automatic dependency generation
# -MMD generates dependency file (.d) alongside object file
# -MP adds phony targets for headers to avoid errors if header is deleted
# -MF explicitly sets the dependency file path
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -MF $(OBJ_DIR)/$*.d -c $< -o $@

# Build static library
$(BUILD_DIR)/libhttpserver.a: $(OBJS) | $(BUILD_DIR)
	ar rcs $@ $(OBJS)

# Build test executables
$(BUILD_DIR)/test_%: $(TEST_DIR)/test_%.c $(BUILD_DIR)/libhttpserver.a | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -L$(BUILD_DIR) -lhttpserver $(LDFLAGS) -o $@

# Test target
test: $(TEST_TARGETS)
	@echo "Running all tests..."
	@for test in $(TEST_TARGETS); do \
		echo "Running $$test..."; \
		$$test || exit 1; \
	done
	@echo "All tests passed!"

# Examples are now in separate directories with their own Makefiles
# To build and run an example:
#   cd examples/simple_server && make run
#   cd examples/basic_server && make run
#   cd examples/cookie_demo && make run
#   cd examples/json_api && make run
#   cd examples/query_params && make run

# Clean target
clean:
	rm -rf $(BUILD_DIR)

# Clean and rebuild
rebuild: clean all

# Installation targets
# Note: install only installs the library, NOT examples
# The library must be built first with 'make all' (as regular user)
install: $(BUILD_DIR)/libhttpserver.a
	@if [ ! -f $(BUILD_DIR)/libhttpserver.a ]; then \
		echo "Error: Library not found. Please run 'make all' first."; \
		exit 1; \
	fi
	@echo "Installing HTTP Server library to $(PREFIX)..."
	@mkdir -p $(INCLUDE_DIR)
	@mkdir -p $(LIB_DIR)
	@mkdir -p $(PKGCONFIG_DIR)
	@echo "Installing headers..."
	@cp src/include/httpserver/*.h $(INCLUDE_DIR)/
	@echo "Installing library..."
	@cp $(BUILD_DIR)/libhttpserver.a $(LIB_DIR)/
	@echo "Installing pkg-config file..."
	@sed 's|^prefix=.*|prefix=$(PREFIX)|' httpserver.pc > $(PKGCONFIG_DIR)/httpserver.pc
	@if [ -w $(LIB_DIR) ] || [ -w $(PREFIX) ]; then \
		echo "Running ldconfig..."; \
		ldconfig 2>/dev/null || true; \
	fi
	@echo "Installation complete!"
	@echo "Note: Examples are not installed. Each example has its own Makefile."
	@echo "  To build and run an example: cd examples/<example_name> && make run"

uninstall:
	@echo "Uninstalling HTTP Server library from $(PREFIX)..."
	@rm -rf $(INCLUDE_DIR)
	@rm -f $(LIB_DIR)/libhttpserver.a
	@rm -f $(PKGCONFIG_DIR)/httpserver.pc
	@if [ -w $(LIB_DIR) ] || [ -w $(PREFIX) ]; then \
		echo "Running ldconfig..."; \
		ldconfig 2>/dev/null || true; \
	fi
	@echo "Uninstallation complete!"

# Include dependency files
-include $(DEPS)

# Phony targets
.PHONY: all rebuild test clean fix-permissions install uninstall
