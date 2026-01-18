/**
 * @file worker_pool_demo.c
 * @brief Example demonstrating worker pool for parallel request processing
 *
 * This example demonstrates:
 * - Creating a worker pool with multiple threads
 * - Parallel processing of multiple requests
 * - Thread-safe request handling
 */

#define _POSIX_C_SOURCE 200809L
#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/**
 * @brief Handler for the root route
 */
void root_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "Worker Pool Demo\n"
                               "This server uses a thread pool for parallel request processing.\n"
                               "Multiple requests can be handled concurrently.\n");
}

/**
 * @brief Handler that simulates some work
 */
void work_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  // Simulate some processing work
  // In worker pool mode, this doesn't block other requests
  struct timespec delay = {0, 100000000};  // 100ms delay
  nanosleep(&delay, NULL);
  
  char body[256];
  snprintf(body, sizeof(body),
           "Request processed by worker thread.\n"
           "This took 100ms, but other requests were handled in parallel.\n");
  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /info route
 */
void info_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  char body[512];
  snprintf(body, sizeof(body),
           "Worker Pool Information:\n"
           "- Worker threads: 8\n"
           "- Parallel request processing: Enabled\n"
           "- Thread-safe task queue: Active\n");
  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting HTTP server with worker pool on port 8080...\n");
  printf("Worker Pool features:\n");
  printf("  - 8 worker threads for parallel processing\n");
  printf("  - Thread-safe task queue\n");
  printf("  - Automatic load distribution\n");
  printf("\nTry these URLs:\n");
  printf("  curl http://localhost:8080/\n");
  printf("  curl http://localhost:8080/info\n");
  printf("  curl http://localhost:8080/work\n");
  printf("\nTo test parallel processing, run:\n");
  printf("  time (for i in {1..20}; do curl -s http://localhost:8080/work > /dev/null & done; wait)\n");
  printf("  (Should complete in ~200ms with 8 workers, not 2 seconds)\n");
  printf("\nPress Ctrl+C to stop\n\n");

  // Create server on port 8080
  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Configure worker pool (8 worker threads)
  if (http_server_set_worker_pool_size(server, 10) != 0) {
    fprintf(stderr, "Failed to create worker pool\n");
    http_server_destroy(server);
    return EXIT_FAILURE;
  }

  // Register routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/info", info_handler);
  http_server_register_route(server, "GET", "/work", work_handler);

  // Start server (blocks until stopped)
  int result = http_server_start(server);

  // Cleanup
  http_server_destroy(server);

  if (result != 0) {
    fprintf(stderr, "Server error\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

