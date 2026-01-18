/**
 * @file router.c
 * @brief Implementation of route matching and handler dispatch
 */

#include <ctype.h>
#include <httpserver/request.h>
#include <httpserver/router.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "utils.h"

static int is_parameterized_pattern(const char* pattern) {
  if (pattern == NULL) {
    return 0;
  }
  return strstr(pattern, "<") != NULL && strstr(pattern, ">") != NULL;
}

static int match_route_pattern(const char* pattern, const char* path,
                               http_request_t* req, int is_prefix) {
  if (pattern == NULL || path == NULL) {
    return 0;
  }

  // Prefix match (for reverse proxy)
  if (is_prefix) {
    size_t pattern_len = strlen(pattern);
    // Check if path starts with pattern
    if (strncmp(path, pattern, pattern_len) == 0) {
      // Also check that it's a complete segment match
      // (path should be exactly pattern or path[pattern_len] should be '/' or '\0')
      if (path[pattern_len] == '\0' || path[pattern_len] == '/') {
        return 1;
      }
    }
    return 0;
  }

  // Exact match
  if (strcmp(pattern, path) == 0) {
    return 1;
  }

  // Check if pattern is parameterized
  if (!is_parameterized_pattern(pattern)) {
    return 0;
  }

  // Split pattern and path into segments
  int pattern_count = 0;
  char** pattern_segments = string_split(pattern, '/', &pattern_count);
  if (pattern_segments == NULL) {
    return 0;
  }

  int path_count = 0;
  char** path_segments = string_split(path, '/', &path_count);
  if (path_segments == NULL) {
    string_split_free(pattern_segments, pattern_count);
    return 0;
  }

  // Must have same number of segments
  if (pattern_count != path_count) {
    string_split_free(pattern_segments, pattern_count);
    string_split_free(path_segments, path_count);
    return 0;
  }

  // Match segments
  int match = 1;
  for (int i = 0; i < pattern_count; i++) {
    const char* pattern_seg = pattern_segments[i];
    const char* path_seg = path_segments[i];

    // Check if pattern segment is a parameter
    if (pattern_seg[0] == '<' && pattern_seg[strlen(pattern_seg) - 1] == '>') {
      // Extract parameter name and type
      // Format: <type:name> or <name>
      char* param_str = string_dup(pattern_seg + 1);
      if (param_str == NULL) {
        match = 0;
        break;
      }
      param_str[strlen(param_str) - 1] = '\0';  // Remove trailing '>'

      // Find colon
      char* colon = strchr(param_str, ':');
      char* param_name;
      if (colon != NULL) {
        *colon = '\0';
        param_name = colon + 1;
        // Validate type if specified (for now, we accept any type)
      } else {
        param_name = param_str;
      }

      // Extract parameter value from path
      if (req != NULL && path_seg != NULL) {
        http_request_set_route_param(req, param_name, path_seg);
      }

      free(param_str);
    } else {
      // Exact match required
      if (strcmp(pattern_seg, path_seg) != 0) {
        match = 0;
        break;
      }
    }
  }

  string_split_free(pattern_segments, pattern_count);
  string_split_free(path_segments, path_count);

  return match;
}

router_t* router_create(void) {
  router_t* router = (router_t*)malloc(sizeof(router_t));
  if (router == NULL) {
    return NULL;
  }
  router->routes = NULL;
  return router;
}

int router_register(router_t* router, const char* method, const char* pattern,
                    route_handler_t handler) {
  if (router == NULL || method == NULL || pattern == NULL || handler == NULL) {
    return -1;
  }

  route_t* new_route = (route_t*)malloc(sizeof(route_t));
  if (new_route == NULL) {
    return -1;
  }

  new_route->method = string_dup(method);
  new_route->pattern = string_dup(pattern);
  new_route->handler = handler;
  new_route->is_parameterized = is_parameterized_pattern(pattern);
  new_route->is_prefix = 0;  // Default: not a prefix route
  new_route->next = NULL;

  if (new_route->method == NULL || new_route->pattern == NULL) {
    free(new_route->method);
    free(new_route->pattern);
    free(new_route);
    return -1;
  }

  // Insert routes: exact matches first, then parameterized
  if (router->routes == NULL || !new_route->is_parameterized) {
    // Insert at head (for exact matches) or if list is empty
    new_route->next = router->routes;
    router->routes = new_route;
  } else {
    // Find insertion point for parameterized routes
    route_t* current = router->routes;
    while (current->next != NULL && !current->next->is_parameterized) {
      current = current->next;
    }
    new_route->next = current->next;
    current->next = new_route;
  }

  return 0;
}

int router_register_prefix(router_t* router, const char* method,
                           const char* pattern, route_handler_t handler) {
  if (router == NULL || method == NULL || pattern == NULL || handler == NULL) {
    return -1;
  }

  route_t* new_route = (route_t*)malloc(sizeof(route_t));
  if (new_route == NULL) {
    return -1;
  }

  new_route->method = string_dup(method);
  new_route->pattern = string_dup(pattern);
  new_route->handler = handler;
  new_route->is_parameterized = 0;  // Prefix routes are not parameterized
  new_route->is_prefix = 1;  // Mark as prefix route
  new_route->next = NULL;

  if (new_route->method == NULL || new_route->pattern == NULL) {
    free(new_route->method);
    free(new_route->pattern);
    free(new_route);
    return -1;
  }

  // Insert prefix routes at the end (after exact and parameterized routes)
  if (router->routes == NULL) {
    router->routes = new_route;
  } else {
    route_t* current = router->routes;
    while (current->next != NULL) {
      current = current->next;
    }
    current->next = new_route;
  }

  return 0;
}

int router_dispatch(router_t* router, const char* method, const char* path,
                    http_request_t* req, http_response_t* res) {
  if (router == NULL || method == NULL || path == NULL || req == NULL ||
      res == NULL) {
    return -1;
  }

  route_t* current = router->routes;
  while (current != NULL) {
    // Check method (allow "*" to match all methods)
    int method_matches = (strcasecmp(current->method, method) == 0 ||
                          (current->method != NULL && strcmp(current->method, "*") == 0));
    
    if (method_matches) {
      // Try to match pattern
      int pattern_matches = match_route_pattern(current->pattern, path, req, current->is_prefix);
      if (pattern_matches) {
        // Call handler
        current->handler(req, res);
        return 0;
      }
    }
    current = current->next;
  }

  return -1;  // No match found
}

void router_destroy(router_t* router) {
  if (router == NULL) {
    return;
  }

  route_t* current = router->routes;
  while (current != NULL) {
    route_t* next = current->next;
    free(current->method);
    free(current->pattern);
    free(current);
    current = next;
  }

  free(router);
}
