# Makefile for file_serving_demo example

CC = gcc
CFLAGS = -Wall -Wextra -g -std=c11
LDFLAGS = -lcjson -lpthread

# Paths
ROOT_DIR = ../..
BUILD_DIR = $(ROOT_DIR)/build
EXAMPLE_NAME = file_serving_demo
TARGET = $(EXAMPLE_NAME)

# Check if library is installed or use local build
PKG_CONFIG = pkg-config
HAS_PKG_CONFIG = $(shell $(PKG_CONFIG) --exists httpserver 2>/dev/null && echo yes || echo no)

ifeq ($(HAS_PKG_CONFIG),yes)
	# Use installed library
	CFLAGS += $(shell $(PKG_CONFIG) --cflags httpserver)
	LDFLAGS += $(shell $(PKG_CONFIG) --libs httpserver)
	LIB_PATH = 
else
	# Use local build
	CFLAGS += -I$(ROOT_DIR)/src/include
	LIB_PATH = -L$(BUILD_DIR)
	LDFLAGS += -lhttpserver
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(EXAMPLE_NAME).c
	@if [ "$(HAS_PKG_CONFIG)" != "yes" ] && [ ! -f $(BUILD_DIR)/libhttpserver.a ]; then \
		echo "Error: Library not found. Please run 'make all' in the root directory first."; \
		exit 1; \
	fi
	@echo "Building $(EXAMPLE_NAME)..."
	$(CC) $(CFLAGS) $< $(LIB_PATH) $(LDFLAGS) -o $@

clean:
	rm -f $(TARGET)
	rm -rf web

run: $(TARGET)
	@echo "Starting $(EXAMPLE_NAME) on http://localhost:8080"
	@echo "Press Ctrl+C to stop"
	./$(TARGET)


