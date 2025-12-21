/**
 * @file server.h
 * @brief Main server API
 */

#ifndef HTTPSERVER_SERVER_H
#define HTTPSERVER_SERVER_H

#include "request.h"
#include "response.h"
#include "router.h"

/**
 * @brief HTTP server structure
 */
typedef struct {
  int port;
  int socket_fd;
  int running;
  router_t* router;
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

#endif  // HTTPSERVER_SERVER_H
