/**
 * @file reverse_proxy_demo.c
 * @brief Reverse proxy example demonstrating request forwarding to backend servers
 *
 * This example demonstrates:
 * - Setting up a reverse proxy route
 * - Forwarding HTTP requests to backend servers
 * - Handling responses from backend servers
 * - Combining reverse proxy with other routes
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Handler for the root route (local)
 */
void root_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res,
                         "Reverse Proxy Demo Server\n"
                         "========================\n\n"
                         "Available routes:\n"
                         "  / - This page (local)\n"
                         "  /api/* - Proxied to backend server\n"
                         "  /status - Server status (local)\n");
}

/**
 * @brief Handler for /status route (local)
 */
void status_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_header(res, "Content-Type", "application/json");
  http_response_set_body(res,
                         "{\n"
                         "  \"status\": \"running\",\n"
                         "  \"server\": \"reverse_proxy_demo\",\n"
                         "  \"features\": [\"reverse_proxy\"]\n"
                         "}\n");
}

int main(int argc, char* argv[]) {
  int port = 8080;
  const char* backend_host = "httpbin.org";
  int backend_port = 80;

  // Parse command line arguments
  if (argc > 1) {
    port = atoi(argv[1]);
  }
  if (argc > 2) {
    backend_host = argv[2];
  }
  if (argc > 3) {
    backend_port = atoi(argv[3]);
  }

  printf("Starting Reverse Proxy Demo Server on port %d\n", port);
  printf("Backend server: %s:%d\n", backend_host, backend_port);
  printf("\n");

  // Create server
  http_server_t* server = http_server_create(port);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return 1;
  }

  // Register local routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/status", status_handler);

  // Register reverse proxy route
  // This will forward all requests to /api/* to the backend server
  printf("Registering reverse proxy: /api/* -> %s:%d\n", backend_host,
         backend_port);
  printf("Proxy logging: ENABLED\n");
  if (http_server_register_reverse_proxy(server, "*", "/api", backend_host,
                                         backend_port, 10, 1) != 0) {
    fprintf(stderr, "Failed to register reverse proxy route\n");
    http_server_destroy(server);
    return 1;
  }

  // Optional: Enable worker pool for better performance
  http_server_set_worker_pool_size(server, 4);

  // Optional: Enable epoll for async I/O
  http_server_set_epoll_mode(server, 1);
  http_server_set_max_connections(server, 1024);

  printf("Server started. Listening on http://localhost:%d\n", port);
  printf("\n");
  printf("Try these URLs:\n");
  printf("  http://localhost:%d/ - Local route\n", port);
  printf("  http://localhost:%d/status - Local status\n", port);
  printf("  http://localhost:%d/api/get - Proxied to backend\n", port);
  printf("  http://localhost:%d/api/post - Proxied to backend\n", port);
  printf("\n");
  printf("Press Ctrl+C to stop\n");

  // Start server (blocks)
  if (http_server_start(server) != 0) {
    fprintf(stderr, "Failed to start server\n");
    http_server_destroy(server);
    return 1;
  }

  // Cleanup (should not reach here in normal operation)
  http_server_destroy(server);
  return 0;
}

