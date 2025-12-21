/**
 * @file server.c
 * @brief Implementation of HTTP server
 */

#include <arpa/inet.h>
#include <errno.h>
#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/router.h>
#include <httpserver/server.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static http_server_t* g_server = NULL;

static void signal_handler(int sig) {
  (void)sig;
  if (g_server != NULL) {
    http_server_stop(g_server);
  }
}

http_server_t* http_server_create(int port) {
  http_server_t* server = (http_server_t*)malloc(sizeof(http_server_t));
  if (server == NULL) {
    return NULL;
  }

  server->port = port;
  server->socket_fd = -1;
  server->running = 0;
  server->router = router_create();

  if (server->router == NULL) {
    free(server);
    return NULL;
  }

  // Setup signal handler for graceful shutdown
  g_server = server;
  signal(SIGINT, signal_handler);
  signal(SIGTERM, signal_handler);

  return server;
}

int http_server_register_route(http_server_t* server, const char* method,
                               const char* path, route_handler_t handler) {
  if (server == NULL || method == NULL || path == NULL || handler == NULL) {
    return -1;
  }
  return router_register(server->router, method, path, handler);
}

static void handle_client(int client_fd, router_t* router) {
  // Parse request
  http_request_t* req = http_request_parse(client_fd);
  if (req == NULL) {
    close(client_fd);
    return;
  }

  // Create response
  http_response_t* res = http_response_create();
  if (res == NULL) {
    http_request_destroy(req);
    close(client_fd);
    return;
  }

  // Dispatch to router
  int matched = router_dispatch(router, req->method, req->path, req, res);

  if (matched != 0) {
    // 404 Not Found
    http_response_set_status(res, 404);
    http_response_set_body(res, "Not Found");
  }

  // Send response
  char* response_str = http_response_to_string(res);
  if (response_str != NULL) {
    write(client_fd, response_str, strlen(response_str));
    free(response_str);
  }

  // Cleanup
  http_request_destroy(req);
  http_response_destroy(res);
  close(client_fd);
}

int http_server_start(http_server_t* server) {
  if (server == NULL) {
    return -1;
  }

  // Create socket
  server->socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server->socket_fd < 0) {
    return -1;
  }

  // Set socket options
  int opt = 1;
  if (setsockopt(server->socket_fd, SOL_SOCKET, SO_REUSEADDR, &opt,
                 sizeof(opt)) < 0) {
    close(server->socket_fd);
    server->socket_fd = -1;
    return -1;
  }

  // Bind socket
  struct sockaddr_in address;
  memset(&address, 0, sizeof(address));
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY;
  address.sin_port = htons(server->port);

  if (bind(server->socket_fd, (struct sockaddr*)&address, sizeof(address)) <
      0) {
    close(server->socket_fd);
    server->socket_fd = -1;
    return -1;
  }

  // Listen
  if (listen(server->socket_fd, 10) < 0) {
    close(server->socket_fd);
    server->socket_fd = -1;
    return -1;
  }

  server->running = 1;

  // Main event loop
  while (server->running) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_fd =
        accept(server->socket_fd, (struct sockaddr*)&client_addr, &client_len);

    if (client_fd < 0) {
      if (server->running) {
        continue;  // Error, but keep running
      }
      break;  // Server stopped
    }

    // Handle client (single-threaded for now)
    handle_client(client_fd, server->router);
  }

  return 0;
}

void http_server_stop(http_server_t* server) {
  if (server == NULL) {
    return;
  }
  server->running = 0;
  if (server->socket_fd >= 0) {
    close(server->socket_fd);
    server->socket_fd = -1;
  }
}

void http_server_destroy(http_server_t* server) {
  if (server == NULL) {
    return;
  }

  http_server_stop(server);

  if (server->router != NULL) {
    router_destroy(server->router);
  }

  free(server);
  g_server = NULL;
}
