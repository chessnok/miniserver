/**
 * @file router.h
 * @brief Route matching and handler dispatch
 */

#ifndef HTTPSERVER_ROUTER_H
#define HTTPSERVER_ROUTER_H

#include "request.h"
#include "response.h"

/**
 * @brief Route handler function type
 */
typedef void (*route_handler_t)(http_request_t* req, http_response_t* res);

/**
 * @brief Route entry
 */
typedef struct route {
  char* method;
  char* pattern;
  route_handler_t handler;
  int is_parameterized;  // 1 if pattern contains parameters, 0 otherwise
  int is_prefix;  // 1 if pattern should match as prefix, 0 otherwise
  struct route* next;
} route_t;

/**
 * @brief Router structure
 */
typedef struct {
  route_t* routes;
} router_t;

/**
 * @brief Create a new router
 * @return New router, or NULL on failure
 */
router_t* router_create(void);

/**
 * @brief Register a route
 * @param router Router instance
 * @param method HTTP method (GET, POST, etc.)
 * @param pattern Route pattern (e.g., "/user/<int:id>/profile/")
 * @param handler Route handler function
 * @return 0 on success, -1 on failure
 */
int router_register(router_t* router, const char* method, const char* pattern,
                    route_handler_t handler);

/**
 * @brief Register a prefix route (matches any path starting with pattern)
 * @param router Router instance
 * @param method HTTP method (GET, POST, etc., or "*" for all methods)
 * @param pattern Route prefix pattern (e.g., "/api")
 * @param handler Route handler function
 * @return 0 on success, -1 on failure
 */
int router_register_prefix(router_t* router, const char* method,
                           const char* pattern, route_handler_t handler);

/**
 * @brief Match a route and dispatch handler
 * @param router Router instance
 * @param method HTTP method
 * @param path Request path
 * @param req HTTP request (route parameters will be added)
 * @param res HTTP response
 * @return 0 if route matched and handler was called, -1 if no match
 */
int router_dispatch(router_t* router, const char* method, const char* path,
                    http_request_t* req, http_response_t* res);

/**
 * @brief Destroy router and free memory
 * @param router Router to destroy
 */
void router_destroy(router_t* router);

#endif  // HTTPSERVER_ROUTER_H
