/**
 * @file epoll_demo.c
 * @brief Example demonstrating epoll-based asynchronous I/O
 *
 * This example demonstrates:
 * - Enabling epoll mode for event-driven I/O
 * - Configuring maximum connections
 * - Handling multiple concurrent connections efficiently
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Handler for the root route
 */
void root_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "Epoll mode is enabled!\n"
                               "This server uses event-driven I/O with epoll.\n"
                               "Try making multiple concurrent requests.\n");
}

/**
 * @brief Handler for /status route
 */
void status_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  char body[512];
  snprintf(body, sizeof(body),
           "Server Status:\n"
           "- Epoll mode: Enabled\n"
           "- Event-driven I/O: Active\n"
           "- Non-blocking operations: Yes\n");
  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /concurrent route - demonstrates concurrent handling
 */
void concurrent_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  // Simulate some processing time
  // In epoll mode, this doesn't block other connections
  char body[256];
  snprintf(body, sizeof(body),
           "This request was handled concurrently.\n"
           "Other requests can be processed simultaneously.\n");
  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting HTTP server with epoll mode on port 8080...\n");
  printf("Epoll features:\n");
  printf("  - Event-driven I/O model\n");
  printf("  - Non-blocking accept and read operations\n");
  printf("  - Edge-triggered mode for maximum efficiency\n");
  printf("  - Supports up to 1000 concurrent connections\n");
  printf("\nTry these URLs:\n");
  printf("  curl http://localhost:8080/\n");
  printf("  curl http://localhost:8080/status\n");
  printf("  curl http://localhost:8080/concurrent\n");
  printf("\nTo test concurrent requests, run:\n");
  printf("  for i in {1..10}; do curl http://localhost:8080/ & done; wait\n");
  printf("\nPress Ctrl+C to stop\n\n");

  // Create server on port 8080
  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Enable epoll mode
  if (http_server_set_epoll_mode(server, 1) != 0) {
    fprintf(stderr, "Failed to enable epoll mode\n");
    http_server_destroy(server);
    return EXIT_FAILURE;
  }

  // Set maximum connections
  if (http_server_set_max_connections(server, 1000) != 0) {
    fprintf(stderr, "Failed to set max connections\n");
    http_server_destroy(server);
    return EXIT_FAILURE;
  }

  // Register routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/status", status_handler);
  http_server_register_route(server, "GET", "/concurrent", concurrent_handler);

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


