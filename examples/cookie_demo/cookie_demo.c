/**
 * @file cookie_demo.c
 * @brief Example HTTP server demonstrating cookie management
 *
 * This example demonstrates:
 * - Reading cookies from requests
 * - Setting cookies in responses
 * - Cookie attributes (path, domain, max-age, etc.)
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Handler for /set-cookie - sets a cookie
 */
void set_cookie_handler(http_request_t* req, http_response_t* res) {
  (void)req;

  // Create cookie attributes
  cookie_attrs_t attrs = {0};
  attrs.path = "/";
  attrs.max_age = 3600;  // 1 hour
  attrs.http_only = 1;
  attrs.secure = 0;

  // Set cookie
  http_response_set_cookie(res, "session_id", "abc123xyz", &attrs);

  http_response_set_status(res, 200);
  http_response_set_body(res, "Cookie 'session_id' has been set!\n");
}

/**
 * @brief Handler for /get-cookie - reads cookies from request
 */
void get_cookie_handler(http_request_t* req, http_response_t* res) {
  char body[512];
  body[0] = '\0';

  // Get cookies from request
  if (req->cookies != NULL) {
    const char* session_id = cookies_get(req->cookies, "session_id");
    const char* username = cookies_get(req->cookies, "username");

    snprintf(body, sizeof(body),
             "Cookies received:\n"
             "  session_id: %s\n"
             "  username: %s\n",
             session_id ? session_id : "(not set)",
             username ? username : "(not set)");
  } else {
    snprintf(body, sizeof(body), "No cookies found in request.\n");
  }

  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

/**
 * @brief Handler for /set-multiple - sets multiple cookies
 */
void set_multiple_handler(http_request_t* req, http_response_t* res) {
  (void)req;

  // Set first cookie
  cookie_attrs_t attrs1 = {0};
  attrs1.path = "/";
  attrs1.max_age = 3600;
  http_response_set_cookie(res, "username", "john_doe", &attrs1);

  // Set second cookie with different attributes
  cookie_attrs_t attrs2 = {0};
  attrs2.path = "/";
  attrs2.max_age = 86400;  // 24 hours
  attrs2.http_only = 1;
  http_response_set_cookie(res, "preference", "dark_mode", &attrs2);

  http_response_set_status(res, 200);
  http_response_set_body(res, "Multiple cookies have been set!\n");
}

int main(void) {
  printf("Starting cookie demo server on port 8080...\n");
  printf("Try these commands:\n");
  printf("  curl -c cookies.txt http://localhost:8080/set-cookie\n");
  printf("  curl -b cookies.txt http://localhost:8080/get-cookie\n");
  printf("  curl -c cookies.txt http://localhost:8080/set-multiple\n");
  printf("Press Ctrl+C to stop\n\n");

  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register cookie demo routes
  http_server_register_route(server, "GET", "/set-cookie", set_cookie_handler);
  http_server_register_route(server, "GET", "/get-cookie", get_cookie_handler);
  http_server_register_route(server, "GET", "/set-multiple",
                             set_multiple_handler);

  int result = http_server_start(server);
  http_server_destroy(server);

  if (result != 0) {
    fprintf(stderr, "Server error\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
