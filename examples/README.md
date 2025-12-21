# Examples

Each example is in its own directory with a dedicated Makefile.

## Building and Running Examples

### Prerequisites

2. Install the library system-wide:
   ```bash
   sudo make install
   ```

### Running an Example

Navigate to the example directory and use `make run`:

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

### Building Without Running

To build an example without running it:

```bash
cd examples/simple_server
make
```

This creates an executable in the example directory.

### Cleaning

To clean build artifacts for a specific example:

```bash
cd examples/simple_server
make clean
```

## Available Examples

- **simple_server** - Basic HTTP server with simple routes
- **basic_server** - More comprehensive example with multiple routes
- **cookie_demo** - Demonstrates cookie management (reading and setting)
- **json_api** - JSON request/response handling
- **query_params** - Query parameter parsing and usage

Each example runs on port 8080 by default.
