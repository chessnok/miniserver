/**
 * @file basic_server.c
 * @brief Basic HTTP server example with GET, POST, PUT, DELETE routes
 *
 * This example demonstrates:
 * - Creating and starting an HTTP server
 * - Registering route handlers
 * - Handling GET, POST, PUT, DELETE requests
 * - Using route parameters
 * - Reading request body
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

/**
 * @brief Handler for POST /api/users - create a new user
 */
void post_user_handler(http_request_t* req, http_response_t* res) {
  char body[512];

  if (req->body && strlen(req->body) > 0) {
    snprintf(body, sizeof(body), "POST: Created user with data: %s\n",
             req->body);
  } else {
    snprintf(body, sizeof(body), "POST: Created user (no body provided)\n");
  }

  http_response_set_status(res, 201);
  http_response_set_header(res, "Content-Type", "text/plain");
  http_response_set_body(res, body);
}

/**
 * @brief Handler for PUT /api/users/<id> - update a user
 */
void put_user_handler(http_request_t* req, http_response_t* res) {
  const char* id = http_request_get_route_param(req, "id");
  char body[512];

  if (id) {
    if (req->body && strlen(req->body) > 0) {
      snprintf(body, sizeof(body), "PUT: Updated user %s with data: %s\n", id,
               req->body);
    } else {
      snprintf(body, sizeof(body), "PUT: Updated user %s (no body provided)\n",
               id);
    }
  } else {
    snprintf(body, sizeof(body), "PUT: User ID not found\n");
  }

  http_response_set_status(res, 200);
  http_response_set_header(res, "Content-Type", "text/plain");
  http_response_set_body(res, body);
}

/**
 * @brief Handler for DELETE /api/users/<id> - delete a user
 */
void delete_user_handler(http_request_t* req, http_response_t* res) {
  const char* id = http_request_get_route_param(req, "id");
  char body[256];

  if (id) {
    snprintf(body, sizeof(body), "DELETE: Deleted user %s\n", id);
    http_response_set_status(res, 200);
  } else {
    snprintf(body, sizeof(body), "DELETE: User ID not found\n");
    http_response_set_status(res, 404);
  }

  http_response_set_header(res, "Content-Type", "text/plain");
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting basic HTTP server on port 8080...\n");
  printf("Try these URLs:\n");
  printf("  GET:  curl http://localhost:8080/\n");
  printf("  GET:  curl http://localhost:8080/hello\n");
  printf("  GET:  curl http://localhost:8080/info\n");
  printf("  GET:  curl http://localhost:8080/user/123\n");
  printf("  GET:  curl http://localhost:8080/user/123/profile\n");
  printf(
      "  POST: curl -X POST http://localhost:8080/api/users -d "
      "'name=John&email=john@example.com'\n");
  printf(
      "  PUT:  curl -X PUT http://localhost:8080/api/users/123 -d "
      "'name=Jane&email=jane@example.com'\n");
  printf("  DELETE: curl -X DELETE http://localhost:8080/api/users/123\n");
  printf("Press Ctrl+C to stop\n\n");

  // Create server on port 8080
  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register GET routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/hello", hello_handler);
  http_server_register_route(server, "GET", "/info", info_handler);
  http_server_register_route(server, "GET", "/user/<int:id>", user_handler);
  http_server_register_route(server, "GET", "/user/<int:id>/profile",
                             user_profile_handler);

  // Register POST route
  http_server_register_route(server, "POST", "/api/users", post_user_handler);

  // Register PUT route
  http_server_register_route(server, "PUT", "/api/users/<int:id>",
                             put_user_handler);

  // Register DELETE route
  http_server_register_route(server, "DELETE", "/api/users/<int:id>",
                             delete_user_handler);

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
