# Getting Started with HTTP Server Library

This guide will help you get started with the HTTP Server library, from installation to creating your first server.

## Table of Contents

1. [Installation](#installation)
2. [Building from Source](#building-from-source)
3. [Quick Start](#quick-start)
4. [Linking with Your Project](#linking-with-your-project)
5. [Using pkg-config](#using-pkg-config)
6. [Common Use Cases](#common-use-cases)
7. [Examples](#examples)
8. [Troubleshooting](#troubleshooting)

## Installation

### Prerequisites

Before installing the library, ensure you have the following dependencies:

- **GCC** (C11 or later)
- **Make**
- **cJSON library** (installed via the provided script)

### Step 1: Install cJSON

The library requires cJSON for JSON support. Install it using the provided script:

```bash
./third_party_installation.sh
```

This script will download, build, and install cJSON to `/usr/local` (or check if it's already installed).

### Step 2: Build the Library

Build the static library:

```bash
make all
```

This creates `build/libhttpserver.a`.

### Step 3: Install the Library

Install the library system-wide (requires sudo for `/usr/local`):

```bash
sudo make install
```

Or install to a custom prefix:

```bash
make install PREFIX=/path/to/prefix
```

This installs:
- Headers to `$(PREFIX)/include/httpserver/`
- Library to `$(PREFIX)/lib/`
- pkg-config file to `$(PREFIX)/lib/pkgconfig/`

### Step 4: Verify Installation

Check that the library is installed:

```bash
pkg-config --modversion httpserver
```

You should see the version number (1.0.0).

## Building from Source

If you prefer to build without installing, you can use the library directly from the build directory:

```bash
# Build the library
make all

# Run tests
make test
```

## Quick Start

Here's a minimal example to get you started:

```c
#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>

void hello_handler(http_request_t* req, http_response_t* res) {
    (void)req;
    http_response_set_status(res, 200);
    http_response_set_body(res, "Hello, World!\n");
}

int main(void) {
    http_server_t* server = http_server_create(8080);
    if (server == NULL) {
        fprintf(stderr, "Failed to create server\n");
        return EXIT_FAILURE;
    }
    
    http_server_register_route(server, "GET", "/", hello_handler);
    http_server_start(server);
    http_server_destroy(server);
    
    return EXIT_SUCCESS;
}
```

Compile and run:

```bash
gcc -o server server.c $(pkg-config --cflags --libs httpserver)
./server
```

Test it:

```bash
curl http://localhost:8080/
```

## Linking with Your Project

### Method 1: Using pkg-config (Recommended)

This is the easiest way to link the library:

```bash
gcc -o myapp myapp.c $(pkg-config --cflags --libs httpserver)
```

### Method 2: Manual Linking

If pkg-config is not available, link manually:

```bash
gcc -o myapp myapp.c \
    -I/usr/local/include/httpserver \
    -L/usr/local/lib \
    -lhttpserver \
    -lcjson
```

### Method 3: Using Makefile

Add to your Makefile:

```makefile
CFLAGS += $(shell pkg-config --cflags httpserver)
LDFLAGS += $(shell pkg-config --libs httpserver)

myapp: myapp.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)
```

## Using pkg-config

The library provides a pkg-config file for easy discovery and linking.

### Get Compiler Flags

```bash
pkg-config --cflags httpserver
# Output: -I/usr/local/include/httpserver
```

### Get Linker Flags

```bash
pkg-config --libs httpserver
# Output: -L/usr/local/lib -lhttpserver -lcjson
```

### Get Both

```bash
pkg-config --cflags --libs httpserver
```

### Check Installation

```bash
# Check if library is installed
pkg-config --exists httpserver && echo "Installed" || echo "Not found"

# Get version
pkg-config --modversion httpserver

# List all variables
pkg-config --print-variables httpserver
```

## Common Use Cases

### 1. Basic GET Route

```c
void home_handler(http_request_t* req, http_response_t* res) {
    (void)req;
    http_response_set_status(res, 200);
    http_response_set_body(res, "Welcome!\n");
}

http_server_register_route(server, "GET", "/", home_handler);
```

### 2. Route with Parameters

```c
void user_handler(http_request_t* req, http_response_t* res) {
    const char* id = http_request_get_route_param(req, "id");
    char body[256];
    snprintf(body, sizeof(body), "User ID: %s\n", id);
    http_response_set_status(res, 200);
    http_response_set_body(res, body);
}

http_server_register_route(server, "GET", "/user/<int:id>", user_handler);
```

### 3. Query Parameters

```c
void search_handler(http_request_t* req, http_response_t* res) {
    const char* query = query_params_get(req->query_params, "q");
    // Use query parameter...
}
```

### 4. JSON Request/Response

```c
void api_handler(http_request_t* req, http_response_t* res) {
    // Parse JSON from request body
    cJSON* json = json_parse(req->body);
    
    // Create response JSON
    cJSON* response = json_create_object();
    json_add_string(response, "status", "ok");
    char* json_string = json_stringify(response);
    
    http_response_set_status(res, 200);
    http_response_set_header(res, "Content-Type", "application/json");
    http_response_set_body(res, json_string);
    
    cJSON_Delete(json);
    cJSON_Delete(response);
    free(json_string);
}
```

### 5. Cookies

```c
// Set cookie
cookie_attrs_t attrs = {0};
attrs.path = "/";
attrs.max_age = 3600;
http_response_set_cookie(res, "session", "abc123", &attrs);

// Read cookie
const char* session = cookies_get(req->cookies, "session");
```

## Examples

The library includes several example programs in the `examples/` directory:

- **basic_server.c**: Simple server with GET routes and parameters
- **json_api.c**: JSON request/response handling
- **cookie_demo.c**: Cookie management examples
- **query_params.c**: Query parameter parsing

Build and run examples:

Each example is in its own directory with a dedicated Makefile. Navigate to the example directory and use `make run`:

```bash
# Basic server example
cd examples/basic_server
make run

# Cookie demo
cd examples/cookie_demo
make run

# JSON API
cd examples/json_api
make run

# Query parameters demo
cd examples/query_params
make run
```

To build an example without running it:

```bash
cd examples/basic_server
make
```

## Troubleshooting

### Library Not Found

If you get "library not found" errors:

```bash
# Check if library is installed
ls /usr/local/lib/libhttpserver.a

# Update library cache
sudo ldconfig
```

### Headers Not Found

If you get "header not found" errors:

```bash
# Check if headers are installed
ls /usr/local/include/httpserver/

# Verify pkg-config
pkg-config --cflags httpserver
```

### cJSON Not Found

If cJSON is not found:

```bash
# Reinstall cJSON
./third_party_installation.sh

# Or install via package manager (Ubuntu/Debian)
sudo apt-get install libcjson-dev
```

### Permission Denied During Installation

If you get permission errors:

```bash
# Use sudo for system-wide installation
sudo make install

# Or install to user directory
make install PREFIX=$HOME/.local
export PKG_CONFIG_PATH=$HOME/.local/lib/pkgconfig:$PKG_CONFIG_PATH
```

### Uninstalling

To remove the library:

```bash
sudo make uninstall
```

### Building Examples Fails

If examples fail to build, ensure:

1. The library is built: `make all` (in the root directory)
2. The library is installed system-wide: `sudo make install` (recommended)
   - OR ensure headers are available in `src/include/` directory for local builds
3. cJSON is installed: `./third_party_installation.sh`
4. You're in the correct example directory: `cd examples/<example_name>`
5. The example's Makefile can find the library (check if pkg-config works: `pkg-config --exists httpserver`)



## Next Steps

- Explore the [API documentation](Readme.md)
- Check out the [examples](examples/) directory
- Read the source code in `src/` for implementation details
- Run the test suite: `make test`

## Getting Help

If you encounter issues:

1. Check this guide's troubleshooting section
2. Review the example code
3. Run the test suite to verify your installation
4. Check that all dependencies are installed

Happy coding!

