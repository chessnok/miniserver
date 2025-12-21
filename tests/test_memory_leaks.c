/**
 * @file test_memory_leaks.c
 * @brief Comprehensive memory leak tests for all library components
 *
 * This test file is designed to be run with valgrind to detect memory leaks.
 * All tests should properly allocate and free all memory.
 *
 * Run with: valgrind --leak-check=full ./build/test_memory_leaks
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <httpserver/cookie.h>
#include <httpserver/headers.h>
#include <httpserver/json_util.h>
#include <httpserver/query.h>
#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/router.h>
#include <httpserver/server.h>

/**
 * @brief Test server create/destroy cycles
 */
static void test_server_memory(void) {
  printf("Testing server memory management...\n");

  // Create and destroy multiple servers
  for (int i = 0; i < 10; i++) {
    http_server_t* server = http_server_create(8080 + i);
    assert(server != NULL);
    assert(server->router != NULL);

    // Register some routes
    http_server_register_route(server, "GET", "/test", NULL);
    http_server_register_route(server, "POST", "/api", NULL);
    http_server_register_route(server, "GET", "/user/<int:id>", NULL);

    http_server_destroy(server);
  }

  printf("  Server memory test: PASSED\n");
}

/**
 * @brief Test router memory management
 */
static void test_router_memory(void) {
  printf("Testing router memory management...\n");

  router_t* router = router_create();
  assert(router != NULL);

  // Register many routes
  for (int i = 0; i < 50; i++) {
    char path[64];
    snprintf(path, sizeof(path), "/route%d", i);
    router_register(router, "GET", path, NULL);
  }

  // Register parameterized routes
  router_register(router, "GET", "/user/<int:id>", NULL);
  router_register(router, "GET", "/post/<string:slug>", NULL);
  router_register(router, "GET", "/api/<int:version>/data", NULL);

  router_destroy(router);

  printf("  Router memory test: PASSED\n");
}

/**
 * @brief Test request/response lifecycle
 */
static void test_request_response_memory(void) {
  printf("Testing request/response memory management...\n");

  // Create and destroy many request/response pairs
  for (int i = 0; i < 100; i++) {
    http_request_t* req = http_request_create();
    http_response_t* res = http_response_create();

    assert(req != NULL);
    assert(res != NULL);

    // Set some data
    http_request_set_route_param(req, "id", "123");
    http_request_set_route_param(req, "name", "test");

    http_response_set_status(res, 200);
    http_response_set_header(res, "Content-Type", "text/plain");
    http_response_set_body(res, "Test body");

    // Serialize response (allocates memory)
    char* response_str = http_response_to_string(res);
    if (response_str) {
      free(response_str);
    }

    http_request_destroy(req);
    http_response_destroy(res);
  }

  printf("  Request/response memory test: PASSED\n");
}

/**
 * @brief Test headers memory management
 */
static void test_headers_memory(void) {
  printf("Testing headers memory management...\n");

  http_headers_t* headers = http_headers_create();
  assert(headers != NULL);

  // Add many headers
  for (int i = 0; i < 100; i++) {
    char key[32];
    char value[32];
    snprintf(key, sizeof(key), "Header%d", i);
    snprintf(value, sizeof(value), "Value%d", i);
    http_headers_set(headers, key, value);
  }

  // Get headers (should not leak)
  for (int i = 0; i < 100; i++) {
    char key[32];
    snprintf(key, sizeof(key), "Header%d", i);
    const char* value = http_headers_get(headers, key);
    (void)value;  // Suppress unused warning
  }

  // Remove some headers
  for (int i = 0; i < 50; i++) {
    char key[32];
    snprintf(key, sizeof(key), "Header%d", i);
    http_headers_remove(headers, key);
  }

  http_headers_destroy(headers);

  printf("  Headers memory test: PASSED\n");
}

/**
 * @brief Test cookies memory management
 */
static void test_cookies_memory(void) {
  printf("Testing cookies memory management...\n");

  // Test cookie parsing
  cookies_t* cookies = cookies_parse("session=abc123; user=john; theme=dark");
  assert(cookies != NULL);

  const char* session = cookies_get(cookies, "session");
  const char* user = cookies_get(cookies, "user");
  const char* theme = cookies_get(cookies, "theme");
  (void)session;
  (void)user;
  (void)theme;

  cookies_destroy(cookies);

  // Test cookie creation and setting
  cookies = cookies_create();
  assert(cookies != NULL);

  for (int i = 0; i < 50; i++) {
    char name[32];
    char value[32];
    snprintf(name, sizeof(name), "cookie%d", i);
    snprintf(value, sizeof(value), "value%d", i);
    cookies_set(cookies, name, value);
  }

  // Test Set-Cookie building
  cookie_attrs_t attrs = {0};
  attrs.path = "/";
  attrs.max_age = 3600;
  attrs.http_only = 1;

  char* set_cookie = cookie_build_set_cookie("test", "value", &attrs);
  if (set_cookie) {
    free(set_cookie);
  }

  cookies_destroy(cookies);

  printf("  Cookies memory test: PASSED\n");
}

/**
 * @brief Test query parameters memory management
 */
static void test_query_params_memory(void) {
  printf("Testing query parameters memory management...\n");

  // Test parsing
  query_params_t* params =
      query_params_parse("key1=value1&key2=value2&key3=value3");
  assert(params != NULL);

  const char* val1 = query_params_get(params, "key1");
  const char* val2 = query_params_get(params, "key2");
  const char* val3 = query_params_get(params, "key3");
  (void)val1;
  (void)val2;
  (void)val3;

  query_params_destroy(params);

  // Test creation and setting
  params = query_params_create();
  assert(params != NULL);

  for (int i = 0; i < 50; i++) {
    char key[32];
    char value[32];
    snprintf(key, sizeof(key), "param%d", i);
    snprintf(value, sizeof(value), "val%d", i);
    query_params_set(params, key, value);
  }

  query_params_destroy(params);

  printf("  Query parameters memory test: PASSED\n");
}

/**
 * @brief Test JSON operations memory management
 */
static void test_json_memory(void) {
  printf("Testing JSON memory management...\n");

  // Test parsing
  const char* json_str = "{\"name\":\"John\",\"age\":30,\"active\":true}";
  cJSON* json = json_parse(json_str);
  assert(json != NULL);

  const char* name = json_get_string(json, "name");
  int age = json_get_int(json, "age", 0);
  int active = json_get_bool(json, "active", 0);
  (void)name;
  (void)age;
  (void)active;

  cJSON_Delete(json);

  // Test creating and stringifying
  for (int i = 0; i < 50; i++) {
    cJSON* obj = json_create_object();
    assert(obj != NULL);

    json_add_string(obj, "name", "Test");
    json_add_int(obj, "count", i);
    json_add_bool(obj, "flag", 1);

    char* str = json_stringify(obj);
    if (str) {
      free(str);
    }

    cJSON_Delete(obj);
  }

  printf("  JSON memory test: PASSED\n");
}

/**
 * @brief Test route parameters memory management
 */
static void test_route_params_memory(void) {
  printf("Testing route parameters memory management...\n");

  http_request_t* req = http_request_create();
  assert(req != NULL);

  // Set many route parameters
  for (int i = 0; i < 50; i++) {
    char key[32];
    char value[32];
    snprintf(key, sizeof(key), "param%d", i);
    snprintf(value, sizeof(value), "value%d", i);
    http_request_set_route_param(req, key, value);
  }

  // Get route parameters
  for (int i = 0; i < 50; i++) {
    char key[32];
    snprintf(key, sizeof(key), "param%d", i);
    const char* value = http_request_get_route_param(req, key);
    (void)value;
  }

  http_request_destroy(req);

  printf("  Route parameters memory test: PASSED\n");
}

/**
 * @brief Test complete request/response cycle with all components
 */
static void test_complete_cycle_memory(void) {
  printf("Testing complete request/response cycle memory...\n");

  for (int i = 0; i < 20; i++) {
    // Create request
    http_request_t* req = http_request_create();
    assert(req != NULL);

    // Set headers
    http_headers_set(req->headers, "Content-Type", "application/json");
    http_headers_set(req->headers, "User-Agent", "TestClient");

    // Set cookies
    cookies_set(req->cookies, "session", "abc123");

    // Set query params
    query_params_set(req->query_params, "page", "1");
    query_params_set(req->query_params, "limit", "10");

    // Set route params
    http_request_set_route_param(req, "id", "123");

    // Create response
    http_response_t* res = http_response_create();
    assert(res != NULL);

    // Set response data
    http_response_set_status(res, 200);
    http_response_set_header(res, "Content-Type", "application/json");

    cookie_attrs_t attrs = {0};
    attrs.path = "/";
    attrs.max_age = 3600;
    http_response_set_cookie(res, "new_session", "xyz789", &attrs);

    // Create JSON response
    cJSON* json = json_create_object();
    json_add_string(json, "status", "ok");
    json_add_int(json, "id", i);
    char* json_str = json_stringify(json);
    http_response_set_body(res, json_str);

    // Serialize response
    char* response_str = http_response_to_string(res);
    if (response_str) {
      free(response_str);
    }

    // Cleanup
    cJSON_Delete(json);
    free(json_str);
    http_request_destroy(req);
    http_response_destroy(res);
  }

  printf("  Complete cycle memory test: PASSED\n");
}

/**
 * @brief Test router dispatch with request/response
 */
static void test_router_dispatch_memory(void) {
  printf("Testing router dispatch memory...\n");

  router_t* router = router_create();
  assert(router != NULL);

  // Register routes
  router_register(router, "GET", "/test", NULL);
  router_register(router, "GET", "/user/<int:id>", NULL);
  router_register(router, "POST", "/api/data", NULL);

  // Dispatch multiple times
  for (int i = 0; i < 50; i++) {
    http_request_t* req = http_request_create();
    http_response_t* res = http_response_create();

    router_dispatch(router, "GET", "/test", req, res);
    router_dispatch(router, "GET", "/user/123", req, res);
    router_dispatch(router, "POST", "/api/data", req, res);

    http_request_destroy(req);
    http_response_destroy(res);
  }

  router_destroy(router);

  printf("  Router dispatch memory test: PASSED\n");
}

int main(void) {
  printf("Running comprehensive memory leak tests...\n");
  printf("(These tests should be run with valgrind)\n\n");

  test_server_memory();
  test_router_memory();
  test_request_response_memory();
  test_headers_memory();
  test_cookies_memory();
  test_query_params_memory();
  test_json_memory();
  test_route_params_memory();
  test_complete_cycle_memory();
  test_router_dispatch_memory();

  printf("\nAll memory leak tests completed!\n");
  printf("Run with valgrind to check for leaks:\n");
  printf("  valgrind --leak-check=full ./build/test_memory_leaks\n");

  return 0;
}
