/**
 * @file json_api.c
 * @brief Example HTTP server with JSON request/response handling
 *
 * This example demonstrates:
 * - Handling POST requests with JSON bodies
 * - Parsing JSON request data
 * - Creating JSON responses
 * - Setting proper Content-Type headers
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Handler for POST /api/data - accepts JSON and returns JSON
 */
void api_data_handler(http_request_t* req, http_response_t* res) {
  // Parse JSON from request body
  cJSON* json = json_parse(req->body);

  if (json == NULL) {
    http_response_set_status(res, 400);
    http_response_set_body(res, "{\"error\": \"Invalid JSON\"}\n");
    http_response_set_header(res, "Content-Type", "application/json");
    return;
  }

  // Extract data from JSON
  const char* name = json_get_string(json, "name");
  int age = json_get_int(json, "age", 0);

  // Create response JSON
  cJSON* response_json = json_create_object();
  json_add_string(response_json, "status", "success");
  json_add_string(response_json, "received_name", name ? name : "unknown");
  json_add_int(response_json, "received_age", age);
  json_add_int(response_json, "processed", 1);

  // Serialize to string
  char* json_string = json_stringify(response_json);

  // Set response
  http_response_set_status(res, 200);
  http_response_set_header(res, "Content-Type", "application/json");
  http_response_set_body(res, json_string);

  // Cleanup
  cJSON_Delete(json);
  cJSON_Delete(response_json);
  free(json_string);
}

/**
 * @brief Handler for GET /api/info - returns JSON info
 */
void api_info_handler(http_request_t* req, http_response_t* res) {
  (void)req;

  // Create JSON response
  cJSON* json = json_create_object();
  json_add_string(json, "name", "HTTP Server API");
  json_add_string(json, "version", "1.0.0");
  json_add_string(json, "status", "running");

  char* json_string = json_stringify(json);

  http_response_set_status(res, 200);
  http_response_set_header(res, "Content-Type", "application/json");
  http_response_set_body(res, json_string);

  cJSON_Delete(json);
  free(json_string);
}

int main(void) {
  printf("Starting JSON API server on port 8080...\n");
  printf("Try these commands:\n");
  printf("  curl http://localhost:8080/api/info\n");
  printf("  curl -X POST http://localhost:8080/api/data \\\n");
  printf("    -H 'Content-Type: application/json' \\\n");
  printf("    -d '{\"name\":\"John\",\"age\":30}'\n");
  printf("Press Ctrl+C to stop\n\n");

  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register JSON API routes
  http_server_register_route(server, "GET", "/api/info", api_info_handler);
  http_server_register_route(server, "POST", "/api/data", api_data_handler);

  int result = http_server_start(server);
  http_server_destroy(server);

  if (result != 0) {
    fprintf(stderr, "Server error\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
