/**
 * @file server.c
 * @brief Implementation of HTTP server
 */

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/reverse_proxy.h>
#include <httpserver/router.h>
#include <httpserver/server.h>
#include <httpserver/worker_pool.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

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
  server->use_epoll = 0;
  server->epoll_fd = -1;
  server->max_connections = 1024;
  server->worker_pool = NULL;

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

  // Store client_fd in request for handlers (e.g., file serving)
  req->client_fd = client_fd;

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

  // Send response if not already sent (e.g., via sendfile)
  if (!res->response_sent) {
    char* response_str = http_response_to_string(res);
    if (response_str != NULL) {
      write(client_fd, response_str, strlen(response_str));
      free(response_str);
    }
  }

  // Cleanup
  http_request_destroy(req);
  http_response_destroy(res);
  close(client_fd);
}

int http_server_set_epoll_mode(http_server_t* server, int enabled) {
  if (server == NULL) {
    return -1;
  }
  server->use_epoll = enabled ? 1 : 0;
  return 0;
}

int http_server_set_max_connections(http_server_t* server, int max_conn) {
  if (server == NULL || max_conn <= 0) {
    return -1;
  }
  server->max_connections = max_conn;
  return 0;
}

int http_server_set_worker_pool_size(http_server_t* server, int num_workers) {
  if (server == NULL) {
    return -1;
  }

  // Destroy existing pool if any
  if (server->worker_pool != NULL) {
    worker_pool_destroy(server->worker_pool);
    server->worker_pool = NULL;
  }

  // Create new pool if num_workers > 0
  if (num_workers > 0) {
    server->worker_pool = worker_pool_create(num_workers);
    if (server->worker_pool == NULL) {
      return -1;
    }
  }

  return 0;
}

/**
 * @brief Proxy route entry for storing path->config mappings
 */
typedef struct proxy_route {
  char* path_pattern;
  reverse_proxy_config_t* config;
  struct proxy_route* next;
} proxy_route_t;

static proxy_route_t* g_proxy_routes = NULL;
static pthread_mutex_t g_proxy_routes_mutex = PTHREAD_MUTEX_INITIALIZER;

/**
 * @brief Reverse proxy handler that looks up config by path
 * @param req HTTP request
 * @param res HTTP response
 */
static void reverse_proxy_handler(http_request_t* req, http_response_t* res) {
  if (req == NULL || res == NULL) {
    return;
  }

  pthread_mutex_lock(&g_proxy_routes_mutex);

  // Find matching proxy route by path
  proxy_route_t* current = g_proxy_routes;
  reverse_proxy_config_t* config = NULL;

  while (current != NULL) {
    if (current->path_pattern != NULL && current->config != NULL) {
      // Check if request path matches the pattern
      // Simple prefix matching - can be improved with proper route matching
      size_t pattern_len = strlen(current->path_pattern);
      if (strncmp(req->path, current->path_pattern, pattern_len) == 0) {
        config = current->config;
        break;
      }
    }
    current = current->next;
  }

  pthread_mutex_unlock(&g_proxy_routes_mutex);

  if (config != NULL) {
    http_reverse_proxy_forward(req, res, config);
  } else {
    http_response_set_status(res, 502);
    http_response_set_body(res, "Bad Gateway: No proxy configuration found");
  }
}

int http_server_register_reverse_proxy(http_server_t* server, const char* method,
                                       const char* path,
                                       const char* backend_host,
                                       int backend_port, int timeout_seconds,
                                       int enable_logging) {
  if (server == NULL || method == NULL || path == NULL || backend_host == NULL ||
      backend_port <= 0) {
    return -1;
  }

  // Create reverse proxy configuration
  reverse_proxy_config_t* config =
      reverse_proxy_config_create(backend_host, backend_port, timeout_seconds, path);
  if (config == NULL) {
    return -1;
  }

  // Enable logging if requested
  if (enable_logging) {
    reverse_proxy_config_set_logging(config, 1);
  }

  // Store path->config mapping
  proxy_route_t* route = (proxy_route_t*)malloc(sizeof(proxy_route_t));
  if (route == NULL) {
    reverse_proxy_config_destroy(config);
    return -1;
  }

  route->path_pattern = string_dup(path);
  if (route->path_pattern == NULL) {
    free(route);
    reverse_proxy_config_destroy(config);
    return -1;
  }

  route->config = config;

  pthread_mutex_lock(&g_proxy_routes_mutex);
  route->next = g_proxy_routes;
  g_proxy_routes = route;
  pthread_mutex_unlock(&g_proxy_routes_mutex);

  // Register the route as a prefix route so it matches /api, /api/get, /api/post, etc.
  return router_register_prefix(server->router, method, path, reverse_proxy_handler);
}

static int set_nonblocking(int fd) {
  int flags = fcntl(fd, F_GETFL, 0);
  if (flags < 0) {
    return -1;
  }
  return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

static int epoll_add_fd(int epoll_fd, int fd, uint32_t events) {
  struct epoll_event ev;
  ev.events = events;
  ev.data.fd = fd;
  return epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &ev);
}

// Note: epoll_remove_fd is kept for future use (e.g., removing client sockets)
// static int epoll_remove_fd(int epoll_fd, int fd) {
//   return epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, NULL);
// }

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

  // Setup epoll if enabled
  if (server->use_epoll) {
    server->epoll_fd = epoll_create1(EPOLL_CLOEXEC);
    if (server->epoll_fd < 0) {
      close(server->socket_fd);
      server->socket_fd = -1;
      return -1;
    }

    // Set listen socket to non-blocking
    if (set_nonblocking(server->socket_fd) < 0) {
      close(server->epoll_fd);
      close(server->socket_fd);
      server->epoll_fd = -1;
      server->socket_fd = -1;
      return -1;
    }

    // Add listen socket to epoll
    if (epoll_add_fd(server->epoll_fd, server->socket_fd,
                     EPOLLIN | EPOLLET) < 0) {
      close(server->epoll_fd);
      close(server->socket_fd);
      server->epoll_fd = -1;
      server->socket_fd = -1;
      return -1;
    }
  }

  server->running = 1;

  if (server->use_epoll) {
    // Epoll-based event loop
    struct epoll_event* events =
        (struct epoll_event*)malloc(sizeof(struct epoll_event) *
                                    server->max_connections);
    if (events == NULL) {
      if (server->epoll_fd >= 0) {
        close(server->epoll_fd);
        server->epoll_fd = -1;
      }
      close(server->socket_fd);
      server->socket_fd = -1;
      return -1;
    }

    while (server->running) {
      int nfds = epoll_wait(server->epoll_fd, events, server->max_connections,
                            -1);
      if (nfds < 0) {
        if (errno == EINTR) {
          continue;
        }
        break;
      }

      for (int i = 0; i < nfds; i++) {
        if (events[i].data.fd == server->socket_fd) {
          // New connection on listen socket
          while (1) {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            int client_fd = accept(server->socket_fd,
                                   (struct sockaddr*)&client_addr, &client_len);

            if (client_fd < 0) {
              if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No more connections to accept
                break;
              }
              continue;
            }

            // Submit to worker pool or handle directly
            if (server->worker_pool != NULL) {
              worker_pool_submit(server->worker_pool, client_fd,
                                 server->router);
            } else {
              // For epoll mode without worker pool, handle synchronously
              // Note: This is not ideal for performance, worker pool is
              // recommended with epoll
              handle_client(client_fd, server->router);
            }
          }
        }
      }
    }

    free(events);
  } else {
    // Blocking I/O mode (original implementation)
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

      // Submit to worker pool or handle directly
      if (server->worker_pool != NULL) {
        worker_pool_submit(server->worker_pool, client_fd, server->router);
      } else {
        handle_client(client_fd, server->router);
      }
    }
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
  if (server->epoll_fd >= 0) {
    close(server->epoll_fd);
    server->epoll_fd = -1;
  }
}

void http_server_destroy(http_server_t* server) {
  if (server == NULL) {
    return;
  }

  http_server_stop(server);

  if (server->worker_pool != NULL) {
    worker_pool_destroy(server->worker_pool);
    server->worker_pool = NULL;
  }

  if (server->router != NULL) {
    router_destroy(server->router);
  }

  free(server);
  g_server = NULL;
}
