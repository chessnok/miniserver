/**
 * @file test_request.c
 * @brief Tests for request parsing
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include <httpserver/headers.h>
#include <httpserver/request.h>

static void test_request_create(void) {
  http_request_t* req = http_request_create();
  assert(req != NULL);
  assert(req->headers != NULL);
  assert(req->cookies != NULL);
  assert(req->query_params != NULL);
  assert(req->route_params != NULL);
  http_request_destroy(req);
  printf("test_request_create: PASSED\n");
}

static void test_request_route_params(void) {
  http_request_t* req = http_request_create();
  assert(req != NULL);

  assert(http_request_set_route_param(req, "id", "123") == 0);
  const char* id = http_request_get_route_param(req, "id");
  assert(id != NULL);
  assert(strcmp(id, "123") == 0);

  http_request_destroy(req);
  printf("test_request_route_params: PASSED\n");
}

int main(void) {
  test_request_create();
  test_request_route_params();
  printf("All request tests passed!\n");
  return 0;
}
