/**
 * @file test_server.c
 * @brief Tests for server startup and shutdown
 */

#include <arpa/inet.h>
#include <assert.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#include <httpserver/server.h>

static void test_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  http_response_set_status(res, 200);
  http_response_set_body(res, "OK");
}

static void test_server_create(void) {
  http_server_t* server = http_server_create(8080);
  assert(server != NULL);
  assert(server->port == 8080);
  assert(server->router != NULL);
  assert(server->running == 0);
  http_server_destroy(server);
  printf("test_server_create: PASSED\n");
}

static void test_server_register_route(void) {
  http_server_t* server = http_server_create(8080);
  assert(server != NULL);

  assert(http_server_register_route(server, "GET", "/test", test_handler) == 0);
  assert(http_server_register_route(server, "POST", "/api", test_handler) == 0);

  http_server_destroy(server);
  printf("test_server_register_route: PASSED\n");
}

static void test_server_stop(void) {
  http_server_t* server = http_server_create(9999);
  assert(server != NULL);

  http_server_stop(server);
  assert(server->running == 0);

  http_server_destroy(server);
  printf("test_server_stop: PASSED\n");
}

int main(void) {
  test_server_create();
  test_server_register_route();
  test_server_stop();
  printf("All server tests passed!\n");
  return 0;
}
