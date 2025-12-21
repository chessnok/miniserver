/**
 * @file test_integration.c
 * @brief Integration tests for full request/response cycle
 */

#define _POSIX_C_SOURCE 200809L
#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <httpserver/json_util.h>
#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/server.h>

static void json_handler(http_request_t* req, http_response_t* res) {
  // Test JSON parsing from request body
  http_response_set_status(res, 200);
  if (req->body != NULL) {
    cJSON* json = json_parse(req->body);
    if (json != NULL) {
      const char* name = json_get_string(json, "name");
      if (name != NULL) {
        cJSON* response_json = json_create_object();
        if (response_json != NULL) {
          json_add_string(response_json, "message", "Hello");
          json_add_string(response_json, "name", name);
          char* json_str = json_stringify(response_json);
          if (json_str != NULL) {
            http_response_set_header(res, "Content-Type", "application/json");
            http_response_set_body(res, json_str);
            free(json_str);
          } else {
            http_response_set_body(res, "{\"error\":\"Failed to stringify\"}");
          }
          cJSON_Delete(response_json);
        } else {
          http_response_set_body(res,
                                 "{\"error\":\"Failed to create response\"}");
        }
      } else {
        http_response_set_body(res, "{\"error\":\"Name not found\"}");
      }
      cJSON_Delete(json);
    } else {
      http_response_set_body(res, "{\"error\":\"Invalid JSON\"}");
    }
  } else {
    http_response_set_body(res, "{\"error\":\"No body\"}");
  }
}

static void cookie_handler(http_request_t* req, http_response_t* res) {
  // Test cookie reading
  const char* session = cookies_get(req->cookies, "session");
  if (session != NULL) {
    http_response_set_body(res, "Session found");
  } else {
    // Set a cookie
    cookie_attrs_t attrs = {0};
    attrs.path = "/";
    attrs.max_age = 3600;
    http_response_set_cookie(res, "session", "new_session_123", &attrs);
    http_response_set_body(res, "Cookie set");
  }
  http_response_set_status(res, 200);
}

static void query_handler(http_request_t* req, http_response_t* res) {
  // Test query parameters
  const char* name = query_params_get(req->query_params, "name");
  if (name != NULL) {
    char body[256];
    snprintf(body, sizeof(body), "Hello, %s!", name);
    http_response_set_body(res, body);
  } else {
    http_response_set_body(res, "No name parameter");
  }
  http_response_set_status(res, 200);
}

static void route_param_handler(http_request_t* req, http_response_t* res) {
  // Test route parameters
  const char* id = http_request_get_route_param(req, "id");
  if (id != NULL) {
    char body[256];
    snprintf(body, sizeof(body), "User ID: %s", id);
    http_response_set_body(res, body);
  } else {
    http_response_set_body(res, "No ID parameter");
  }
  http_response_set_status(res, 200);
}

static void test_integration_route_params(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/user/<int:id>",
                         route_param_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  assert(router_dispatch(router, "GET", "/user/456", req, res) == 0);
  assert(res->status_code == 200);
  assert(res->body != NULL);
  assert(strstr(res->body, "456") != NULL);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_integration_route_params: PASSED\n");
}

static void test_integration_query_params(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/greet", query_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  // Simulate query parameters
  query_params_set(req->query_params, "name", "Alice");

  assert(router_dispatch(router, "GET", "/greet", req, res) == 0);
  assert(res->status_code == 200);
  assert(res->body != NULL);
  assert(strstr(res->body, "Alice") != NULL);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_integration_query_params: PASSED\n");
}

static void test_integration_cookies(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/cookie", cookie_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  // Simulate cookie
  cookies_set(req->cookies, "session", "existing_session");

  assert(router_dispatch(router, "GET", "/cookie", req, res) == 0);
  assert(res->status_code == 200);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_integration_cookies: PASSED\n");
}

static void test_integration_json(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "POST", "/json", json_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  // Simulate JSON body and path
  req->body = strdup("{\"name\":\"Bob\"}");
  req->path = strdup("/json");

  assert(router_dispatch(router, "POST", "/json", req, res) == 0);
  assert(res->status_code == 200);
  assert(res->body != NULL);
  assert(strstr(res->body, "Bob") != NULL);

  const char* content_type = http_headers_get(res->headers, "Content-Type");
  assert(content_type != NULL);
  assert(strstr(content_type, "application/json") != NULL);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_integration_json: PASSED\n");
}

int main(void) {
  test_integration_route_params();
  test_integration_query_params();
  test_integration_cookies();
  test_integration_json();
  printf("All integration tests passed!\n");
  return 0;
}
