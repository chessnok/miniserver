/**
 * @file test_reverse_proxy.c
 * @brief Tests for reverse proxy functionality
 */

#include <httpserver/reverse_proxy.h>
#include <httpserver/request.h>
#include <httpserver/response.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Need utils for string_dup
#include "../src/utils.h"

/**
 * @brief Test reverse proxy config creation and destruction
 */
void test_reverse_proxy_config_create_destroy(void) {
  printf("Testing reverse proxy config create/destroy...\n");

  reverse_proxy_config_t* config =
      reverse_proxy_config_create("localhost", 8080, 5, NULL);
  assert(config != NULL);
  assert(strcmp(config->backend_host, "localhost") == 0);
  assert(config->backend_port == 8080);
  assert(config->timeout_seconds == 5);
  assert(config->path_prefix == NULL);

  reverse_proxy_config_destroy(config);
  printf("  ✓ Config create/destroy passed\n");
}

/**
 * @brief Test reverse proxy config with default timeout
 */
void test_reverse_proxy_config_default_timeout(void) {
  printf("Testing reverse proxy config default timeout...\n");

  reverse_proxy_config_t* config =
      reverse_proxy_config_create("example.com", 80, 0, NULL);
  assert(config != NULL);
  assert(config->timeout_seconds == 5);  // Default should be 5

  reverse_proxy_config_destroy(config);
  printf("  ✓ Default timeout test passed\n");
}

/**
 * @brief Test reverse proxy config with invalid parameters
 */
void test_reverse_proxy_config_invalid(void) {
  printf("Testing reverse proxy config invalid parameters...\n");

  // NULL host
  reverse_proxy_config_t* config1 =
      reverse_proxy_config_create(NULL, 8080, 5, NULL);
  assert(config1 == NULL);

  // Invalid port
  reverse_proxy_config_t* config2 =
      reverse_proxy_config_create("localhost", -1, 5, NULL);
  assert(config2 == NULL);

  reverse_proxy_config_t* config3 =
      reverse_proxy_config_create("localhost", 0, 5, NULL);
  assert(config3 == NULL);

  printf("  ✓ Invalid parameters test passed\n");
}

/**
 * @brief Test reverse proxy forward with invalid request
 */
void test_reverse_proxy_forward_invalid(void) {
  printf("Testing reverse proxy forward with invalid request...\n");

  reverse_proxy_config_t* config =
      reverse_proxy_config_create("localhost", 8080, 1, NULL);
  assert(config != NULL);

  // NULL request
  http_response_t* res = http_response_create();
  assert(res != NULL);
  int result = http_reverse_proxy_forward(NULL, res, config);
  assert(result != 0);
  http_response_destroy(res);

  // NULL response
  http_request_t* req = http_request_create();
  assert(req != NULL);
  res = http_response_create();
  assert(res != NULL);
  result = http_reverse_proxy_forward(req, NULL, config);
  assert(result != 0);
  http_request_destroy(req);
  http_response_destroy(res);

  // NULL config
  req = http_request_create();
  assert(req != NULL);
  res = http_response_create();
  assert(res != NULL);
  result = http_reverse_proxy_forward(req, res, NULL);
  assert(result != 0);
  http_request_destroy(req);
  http_response_destroy(res);

  reverse_proxy_config_destroy(config);
  printf("  ✓ Invalid forward test passed\n");
}

/**
 * @brief Test reverse proxy forward to unreachable backend
 * Note: This test assumes localhost:99999 is not reachable
 */
void test_reverse_proxy_forward_unreachable(void) {
  printf("Testing reverse proxy forward to unreachable backend...\n");

  reverse_proxy_config_t* config =
      reverse_proxy_config_create("127.0.0.1", 99999, 1, NULL);
  assert(config != NULL);

  http_request_t* req = http_request_create();
  assert(req != NULL);
  req->method = string_dup("GET");
  req->path = string_dup("/test");
  req->version = string_dup("HTTP/1.1");
  req->headers = http_headers_create();
  assert(req->headers != NULL);

  http_response_t* res = http_response_create();
  assert(res != NULL);

  // This should fail to connect
  int result = http_reverse_proxy_forward(req, res, config);
  // Should return error (connection failed)
  assert(result != 0);
  // Response should have error status
  assert(res->status_code == 502 || res->status_code != 200);

  http_request_destroy(req);
  http_response_destroy(res);
  reverse_proxy_config_destroy(config);
  printf("  ✓ Unreachable backend test passed\n");
}

/**
 * @brief Test reverse proxy config with path prefix
 */
void test_reverse_proxy_config_path_prefix(void) {
  printf("Testing reverse proxy config with path prefix...\n");

  reverse_proxy_config_t* config =
      reverse_proxy_config_create("localhost", 8080, 5, "/api");
  assert(config != NULL);
  assert(config->path_prefix != NULL);
  assert(strcmp(config->path_prefix, "/api") == 0);

  reverse_proxy_config_destroy(config);
  printf("  ✓ Path prefix test passed\n");
}

int main(void) {
  printf("Running reverse proxy tests...\n\n");

  test_reverse_proxy_config_create_destroy();
  test_reverse_proxy_config_default_timeout();
  test_reverse_proxy_config_invalid();
  test_reverse_proxy_config_path_prefix();
  test_reverse_proxy_forward_invalid();
  test_reverse_proxy_forward_unreachable();

  printf("\nAll reverse proxy tests passed!\n");
  return 0;
}

