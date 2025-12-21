/**
 * @file basic_server.c
 * @brief Basic HTTP server example with simple GET routes
 *
 * This example demonstrates:
 * - Creating and starting an HTTP server
 * - Registering route handlers
 * - Handling GET requests
 * - Using route parameters
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Handler for the root route
 */
void root_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "Welcome to the HTTP Server!\n");
}

/**
 * @brief Handler for /hello route
 */
void hello_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "Hello, World!\n");
}

/**
 * @brief Handler for /user/<id> route with parameter
 */
void user_handler(http_request_t* req, http_response_t* res) {
  const char* id = http_request_get_route_param(req, "id");
  char body[256];

  if (id) {
    snprintf(body, sizeof(body), "User ID: %s\n", id);
  } else {
    snprintf(body, sizeof(body), "User ID: unknown\n");
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /info route
 */
void info_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "Server is running!\nVersion: 1.0.0\n");
}

/**
 * @brief Handler for /user/<id>/profile route with parameter
 */
void user_profile_handler(http_request_t* req, http_response_t* res) {
  const char* id = http_request_get_route_param(req, "id");
  char body[256];

  if (id) {
    snprintf(body, sizeof(body), "profile of user %s\n", id);
  } else {
    snprintf(body, sizeof(body), "profile of user unknown\n");
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting basic HTTP server on port 8080...\n");
  printf("Try these URLs:\n");
  printf("  curl http://localhost:8080/\n");
  printf("  curl http://localhost:8080/hello\n");
  printf("  curl http://localhost:8080/info\n");
  printf("  curl http://localhost:8080/user/123\n");
  printf("  curl http://localhost:8080/user/123/profile\n");
  printf("Press Ctrl+C to stop\n\n");

  // Create server on port 8080
  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/hello", hello_handler);
  http_server_register_route(server, "GET", "/info", info_handler);
  http_server_register_route(server, "GET", "/user/<int:id>", user_handler);
  http_server_register_route(server, "GET", "/user/<int:id>/profile", user_profile_handler);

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

