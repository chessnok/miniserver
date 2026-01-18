/**
 * @file request.h
 * @brief HTTP request parsing and data structures
 */

#ifndef HTTPSERVER_REQUEST_H
#define HTTPSERVER_REQUEST_H

#include "cookie.h"
#include "headers.h"
#include "query.h"

/**
 * @brief Route parameter entry
 */
typedef struct route_param {
  char* key;
  char* value;
  struct route_param* next;
} route_param_t;

/**
 * @brief Route parameters collection
 */
typedef struct {
  route_param_t* head;
} route_params_t;

/**
 * @brief HTTP request structure
 */
typedef struct {
  char* method;
  char* path;
  char* version;
  http_headers_t* headers;
  cookies_t* cookies;
  query_params_t* query_params;
  char* body;
  route_params_t* route_params;  // Extracted from route pattern
  int client_fd;  // Client file descriptor (for file serving, etc.)
} http_request_t;

/**
 * @brief Create a new HTTP request
 * @return New request, or NULL on failure
 */
http_request_t* http_request_create(void);

/**
 * @brief Parse HTTP request from file descriptor
 * @param fd File descriptor to read from
 * @return Parsed request, or NULL on error
 */
http_request_t* http_request_parse(int fd);

/**
 * @brief Get route parameter value by key
 * @param req HTTP request
 * @param key Parameter key
 * @return Parameter value, or NULL if not found
 */
const char* http_request_get_route_param(const http_request_t* req,
                                         const char* key);

/**
 * @brief Set route parameter
 * @param req HTTP request
 * @param key Parameter key
 * @param value Parameter value
 * @return 0 on success, -1 on failure
 */
int http_request_set_route_param(http_request_t* req, const char* key,
                                 const char* value);

/**
 * @brief Destroy HTTP request and free memory
 * @param req Request to destroy
 */
void http_request_destroy(http_request_t* req);

#endif  // HTTPSERVER_REQUEST_H
