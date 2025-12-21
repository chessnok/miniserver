/**
 * @file test_router.c
 * @brief Tests for router and route matching
 */

#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/router.h>

static int handler_called = 0;
static char* last_path = NULL;

static void test_handler(http_request_t* req, http_response_t* res) {
  handler_called = 1;
  if (req->path != NULL) {
    free(last_path);
    last_path = strdup(req->path);
  }
  http_response_set_status(res, 200);
  http_response_set_body(res, "OK");
}

static void test_router_static_route(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/test", test_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  handler_called = 0;
  assert(router_dispatch(router, "GET", "/test", req, res) == 0);
  assert(handler_called == 1);
  assert(res->status_code == 200);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_router_static_route: PASSED\n");
}

static void test_router_parameterized_route(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/user/<int:id>/profile",
                         test_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  handler_called = 0;
  assert(router_dispatch(router, "GET", "/user/123/profile", req, res) == 0);
  assert(handler_called == 1);

  const char* id = http_request_get_route_param(req, "id");
  assert(id != NULL);
  assert(strcmp(id, "123") == 0);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_router_parameterized_route: PASSED\n");
}

static void test_router_no_match(void) {
  router_t* router = router_create();
  assert(router != NULL);

  assert(router_register(router, "GET", "/test", test_handler) == 0);

  http_request_t* req = http_request_create();
  http_response_t* res = http_response_create();
  assert(req != NULL);
  assert(res != NULL);

  handler_called = 0;
  assert(router_dispatch(router, "GET", "/nonexistent", req, res) == -1);
  assert(handler_called == 0);

  http_request_destroy(req);
  http_response_destroy(res);
  router_destroy(router);
  printf("test_router_no_match: PASSED\n");
}

int main(void) {
  test_router_static_route();
  test_router_parameterized_route();
  test_router_no_match();
  free(last_path);
  printf("All router tests passed!\n");
  return 0;
}
