/**
 * @file query_params.c
 * @brief Example HTTP server demonstrating query parameter parsing
 *
 * This example demonstrates:
 * - Parsing query parameters from URLs
 * - Accessing query parameter values
 * - Building responses with query data
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Handler for /search - demonstrates query parameter parsing
 */
void search_handler(http_request_t* req, http_response_t* res) {
  char body[1024];
  body[0] = '\0';

  // Get query parameters
  if (req->query_params != NULL) {
    const char* query = query_params_get(req->query_params, "q");
    const char* page = query_params_get(req->query_params, "page");
    const char* limit = query_params_get(req->query_params, "limit");

    snprintf(body, sizeof(body),
             "Search Results:\n"
             "  Query: %s\n"
             "  Page: %s\n"
             "  Limit: %s\n",
             query ? query : "(not specified)", page ? page : "1",
             limit ? limit : "10");
  } else {
    snprintf(body, sizeof(body), "No query parameters provided.\n");
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /user - demonstrates user lookup with query params
 */
void user_lookup_handler(http_request_t* req, http_response_t* res) {
  char body[512];

  if (req->query_params != NULL) {
    const char* id = query_params_get(req->query_params, "id");
    const char* format = query_params_get(req->query_params, "format");

    if (id) {
      snprintf(body, sizeof(body),
               "User Lookup:\n"
               "  ID: %s\n"
               "  Format: %s\n",
               id, format ? format : "default");
    } else {
      snprintf(body, sizeof(body), "Error: 'id' parameter is required.\n");
      http_response_set_status(res, 400);
      http_response_set_body(res, body);
      return;
    }
  } else {
    snprintf(body, sizeof(body), "Error: No query parameters provided.\n");
    http_response_set_status(res, 400);
    http_response_set_body(res, body);
    return;
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /api/items - demonstrates multiple query parameters
 */
void items_handler(http_request_t* req, http_response_t* res) {
  char body[1024];

  if (req->query_params != NULL) {
    const char* category = query_params_get(req->query_params, "category");
    const char* sort = query_params_get(req->query_params, "sort");
    const char* order = query_params_get(req->query_params, "order");

    snprintf(body, sizeof(body),
             "Items API Response:\n"
             "  Category: %s\n"
             "  Sort by: %s\n"
             "  Order: %s\n",
             category ? category : "all", sort ? sort : "name",
             order ? order : "asc");
  } else {
    snprintf(body, sizeof(body),
             "Items API Response:\n"
             "  Using default parameters\n");
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting query parameters demo server on port 8080...\n");
  printf("Try these URLs:\n");
  printf("  curl 'http://localhost:8080/search?q=hello&page=1&limit=10'\n");
  printf("  curl 'http://localhost:8080/user?id=123&format=json'\n");
  printf(
      "  curl "
      "'http://localhost:8080/api/"
      "items?category=electronics&sort=price&order=desc'\n");
  printf("Press Ctrl+C to stop\n\n");

  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register query parameter demo routes
  http_server_register_route(server, "GET", "/search", search_handler);
  http_server_register_route(server, "GET", "/user", user_lookup_handler);
  http_server_register_route(server, "GET", "/api/items", items_handler);

  int result = http_server_start(server);
  http_server_destroy(server);

  if (result != 0) {
    fprintf(stderr, "Server error\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
