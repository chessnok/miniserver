/**
 * @file reverse_proxy.h
 * @brief Reverse proxy functionality for forwarding requests to backend servers
 */

#ifndef HTTPSERVER_REVERSE_PROXY_H
#define HTTPSERVER_REVERSE_PROXY_H

#include "request.h"
#include "response.h"

/**
 * @brief Reverse proxy configuration
 */
typedef struct {
  char* backend_host;  // Backend server hostname or IP
  int backend_port;    // Backend server port
  int timeout_seconds; // Connection timeout in seconds
  char* path_prefix;   // Path prefix to strip from request path (e.g., "/api")
  int enable_logging; // Enable logging of proxy operations (0 = disabled, 1 = enabled)
} reverse_proxy_config_t;

/**
 * @brief Create a reverse proxy configuration
 * @param backend_host Backend server hostname or IP address
 * @param backend_port Backend server port number
 * @param timeout_seconds Connection timeout in seconds (0 for default)
 * @param path_prefix Path prefix to strip from request path (can be NULL)
 * @return New reverse proxy configuration, or NULL on failure
 */
reverse_proxy_config_t* reverse_proxy_config_create(const char* backend_host,
                                                    int backend_port,
                                                    int timeout_seconds,
                                                    const char* path_prefix);

/**
 * @brief Destroy reverse proxy configuration and free memory
 * @param config Configuration to destroy
 */
void reverse_proxy_config_destroy(reverse_proxy_config_t* config);

/**
 * @brief Enable or disable logging for reverse proxy
 * @param config Reverse proxy configuration
 * @param enable 1 to enable logging, 0 to disable
 */
void reverse_proxy_config_set_logging(reverse_proxy_config_t* config, int enable);

/**
 * @brief Forward HTTP request to backend server and return response
 * @param req HTTP request from client
 * @param res HTTP response to send to client
 * @param config Reverse proxy configuration
 * @return 0 on success, -1 on failure
 */
int http_reverse_proxy_forward(http_request_t* req, http_response_t* res,
                                const reverse_proxy_config_t* config);

#endif  // HTTPSERVER_REVERSE_PROXY_H

