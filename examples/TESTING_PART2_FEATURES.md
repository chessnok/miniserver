# Testing Part 2 Features

This document describes how to test the three new features: epoll async I/O, worker pool, and file serving.

## Prerequisites

1. Build the library:
   ```bash
   cd /path/to/examproject1-chessnok
   make all
   ```

2. (Optional) Install the library system-wide:
   ```bash
   sudo make install
   ```

## 1. Testing Epoll Async I/O

### Run the example:
```bash
cd examples/epoll_demo
make run
```

### Test concurrent connections:
In another terminal, run:
```bash
# Test multiple concurrent requests
for i in {1..20}; do 
    curl -s http://localhost:8080/ > /dev/null & 
done
wait
echo "All requests completed"
```

### Expected behavior:
- Server handles multiple connections efficiently
- No blocking on I/O operations
- All requests are processed quickly

### Manual test:
```bash
# Single request
curl http://localhost:8080/

# Status endpoint
curl http://localhost:8080/status

# Concurrent endpoint
curl http://localhost:8080/concurrent
```

## 2. Testing Worker Pool

### Run the example:
```bash
cd examples/worker_pool_demo
make run
```

### Test parallel processing:
In another terminal, run:
```bash
# Test 20 requests that each take 100ms
# With 8 workers, this should complete in ~300ms (not 2 seconds)
time (for i in {1..20}; do 
    curl -s http://localhost:8080/work > /dev/null & 
done; wait)
```

### Expected behavior:
- With 8 worker threads, 20 requests taking 100ms each should complete in ~300ms
- Without worker pool, it would take ~2 seconds (sequential processing)
- Multiple requests are processed in parallel

### Manual test:
```bash
# Root endpoint
curl http://localhost:8080/

# Info endpoint
curl http://localhost:8080/info

# Work endpoint (simulates 100ms processing)
curl http://localhost:8080/work
```

## 3. Testing File Serving (sendfile)

### Run the example:
```bash
cd examples/file_serving_demo
make run
```

The example automatically creates test files in a `web/` directory:
- `index.html` - HTML file
- `test.txt` - Text file
- `large.bin` - 1MB binary file for testing large file serving

### Test file serving:
In another terminal, run:
```bash
# Serve index.html (root)
curl http://localhost:8080/

# Serve text file
curl http://localhost:8080/file/test.txt

# Download large file (1MB) - test zero-copy
curl -o /tmp/large.bin http://localhost:8080/file/large.bin
ls -lh /tmp/large.bin  # Should be 1MB

# Test Content-Type detection
curl -I http://localhost:8080/file/test.txt
# Should show: Content-Type: text/plain

curl -I http://localhost:8080/
# Should show: Content-Type: text/html
```

### Test in browser:
Open `http://localhost:8080/` in your browser to see the HTML file.

### Expected behavior:
- Files are served without loading entire content into RAM
- Content-Type headers are set correctly based on file extension
- Large files (>1MB) are served efficiently using zero-copy sendfile()
- No double copying to RAM

### Test large file performance:
```bash
# Create a larger test file (10MB)
dd if=/dev/zero of=examples/file_serving_demo/web/large10.bin bs=1M count=10

# Serve it and measure time
time curl -o /tmp/large10.bin http://localhost:8080/file/large10.bin
```

## 4. Testing Combined Features

You can combine features for maximum performance. Create a custom example:

```c
// Enable both epoll and worker pool
http_server_set_epoll_mode(server, 1);
http_server_set_worker_pool_size(server, 8);

// Use file serving in handlers
http_response_send_file(res, req->client_fd, filepath);
```

## Troubleshooting

### Library not found:
If you get "Library not found" error:
```bash
# Build the library first
cd /path/to/examproject1-chessnok
make all

# Then build the example
cd examples/epoll_demo
make
```

### Port already in use:
If port 8080 is already in use, modify the port in the example:
```c
http_server_t* server = http_server_create(8081);  // Use different port
```

### Permission denied:
If you get permission errors, make sure the example executable has proper permissions:
```bash
chmod +x examples/epoll_demo/epoll_demo
```

## Performance Comparison

### Without features (blocking I/O, single-threaded):
- 20 requests × 100ms = ~2 seconds

### With worker pool (8 workers):
- 20 requests × 100ms / 8 workers = ~300ms

### With epoll + worker pool:
- Even better performance for high concurrency
- Can handle thousands of concurrent connections

### File serving:
- Without sendfile: File loaded into RAM, then sent (double copy)
- With sendfile: Direct transfer from kernel page cache (zero-copy)


