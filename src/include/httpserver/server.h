/**
 * @file server.h
 * @brief Main server API
 */

#ifndef HTTPSERVER_SERVER_H
#define HTTPSERVER_SERVER_H

#include "request.h"
#include "response.h"
#include "reverse_proxy.h"
#include "router.h"
#include "worker_pool.h"

/**
 * @brief HTTP server structure
 */
typedef struct {
  int port;
  int socket_fd;
  int running;
  router_t* router;
  // Epoll support
  int use_epoll;
  int epoll_fd;
  int max_connections;
  // Worker pool support
  worker_pool_t* worker_pool;
} http_server_t;

/**
 * @brief Create a new HTTP server
 * @param port Port number to listen on
 * @return New server instance, or NULL on failure
 */
http_server_t* http_server_create(int port);

/**
 * @brief Register a route handler
 * @param server Server instance
 * @param method HTTP method (GET, POST, PUT, DELETE)
 * @param path Route path pattern (e.g., "/user/<int:id>/profile/")
 * @param handler Route handler function
 * @return 0 on success, -1 on failure
 */
int http_server_register_route(http_server_t* server, const char* method,
                               const char* path, route_handler_t handler);

/**
 * @brief Start the HTTP server
 * @param server Server instance
 * @return 0 on success, -1 on error
 */
int http_server_start(http_server_t* server);

/**
 * @brief Stop the HTTP server
 * @param server Server instance
 */
void http_server_stop(http_server_t* server);

/**
 * @brief Destroy server and free memory
 * @param server Server instance to destroy
 */
void http_server_destroy(http_server_t* server);

/**
 * @brief Enable or disable epoll mode
 * @param server Server instance
 * @param enabled 1 to enable epoll, 0 to disable (use blocking I/O)
 * @return 0 on success, -1 on failure
 */
int http_server_set_epoll_mode(http_server_t* server, int enabled);

/**
 * @brief Set maximum number of connections (for epoll mode)
 * @param server Server instance
 * @param max_conn Maximum number of connections
 * @return 0 on success, -1 on failure
 */
int http_server_set_max_connections(http_server_t* server, int max_conn);

/**
 * @brief Set worker pool size
 * @param server Server instance
 * @param num_workers Number of worker threads (0 to disable worker pool)
 * @return 0 on success, -1 on failure
 */
int http_server_set_worker_pool_size(http_server_t* server, int num_workers);

/**
 * @brief Register a reverse proxy route
 * @param server Server instance
 * @param method HTTP method (GET, POST, PUT, DELETE, or "*" for all methods)
 * @param path Route path pattern (e.g., "/api" or "/api/")
 * @param backend_host Backend server hostname or IP address
 * @param backend_port Backend server port number
 * @param timeout_seconds Connection timeout in seconds (0 for default 5 seconds)
 * @param enable_logging Enable logging for this proxy route (0 = disabled, 1 = enabled)
 * @return 0 on success, -1 on failure
 */
int http_server_register_reverse_proxy(http_server_t* server, const char* method,
                                       const char* path,
                                       const char* backend_host,
                                       int backend_port, int timeout_seconds,
                                       int enable_logging);

#endif  // HTTPSERVER_SERVER_H
