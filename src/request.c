/**
 * @file request.c
 * @brief Implementation of HTTP request parsing
 */

#include <httpserver/http_parser.h>
#include <httpserver/request.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "utils.h"

static void route_params_destroy(route_params_t* params) {
  if (params == NULL) {
    return;
  }
  route_param_t* current = params->head;
  while (current != NULL) {
    route_param_t* next = current->next;
    free(current->key);
    free(current->value);
    free(current);
    current = next;
  }
  free(params);
}

http_request_t* http_request_create(void) {
  http_request_t* req = (http_request_t*)malloc(sizeof(http_request_t));
  if (req == NULL) {
    return NULL;
  }

  req->method = NULL;
  req->path = NULL;
  req->version = NULL;
  req->headers = http_headers_create();
  req->cookies = cookies_create();
  req->query_params = query_params_create();
  req->body = NULL;
  req->client_fd = -1;
  req->route_params = (route_params_t*)malloc(sizeof(route_params_t));
  if (req->route_params == NULL || req->headers == NULL ||
      req->cookies == NULL || req->query_params == NULL) {
    http_request_destroy(req);
    return NULL;
  }
  req->route_params->head = NULL;

  return req;
}

http_request_t* http_request_parse(int fd) {
  if (fd < 0) {
    return NULL;
  }

  http_request_t* req = http_request_create();
  if (req == NULL) {
    return NULL;
  }

  char buffer[4096];
  ssize_t n = read_line(fd, buffer, sizeof(buffer));
  if (n <= 0) {
    http_request_destroy(req);
    return NULL;
  }

  // Parse request line
  if (http_parse_request_line(buffer, &req->method, &req->path,
                              &req->version) != 0) {
    http_request_destroy(req);
    return NULL;
  }

  // Extract query parameters from path
  char* query_start = strchr(req->path, '?');
  if (query_start != NULL) {
    *query_start = '\0';
    query_start++;
    query_params_destroy(req->query_params);
    req->query_params = query_params_parse(query_start);
    if (req->query_params == NULL) {
      http_request_destroy(req);
      return NULL;
    }
  }

  // Parse headers
  while ((n = read_line(fd, buffer, sizeof(buffer))) > 0) {
    // Empty line indicates end of headers
    if (buffer[0] == '\r' || buffer[0] == '\n' || buffer[0] == '\0') {
      break;
    }

    char* key = NULL;
    char* value = NULL;
    if (http_parse_header_line(buffer, &key, &value) == 0) {
      http_headers_set(req->headers, key, value);
      free(key);
      free(value);
    }
  }

  // Parse cookies from Cookie header
  const char* cookie_header = http_headers_get(req->headers, "Cookie");
  if (cookie_header != NULL) {
    cookies_destroy(req->cookies);
    req->cookies = cookies_parse(cookie_header);
    if (req->cookies == NULL) {
      http_request_destroy(req);
      return NULL;
    }
  }

  // Read body if Content-Length is present
  const char* content_length_str =
      http_headers_get(req->headers, "Content-Length");
  if (content_length_str != NULL) {
    int content_length = atoi(content_length_str);
    if (content_length > 0 && content_length < 1024 * 1024) {  // Max 1MB
      req->body = (char*)malloc(content_length + 1);
      if (req->body != NULL) {
        ssize_t total_read = 0;
        while (total_read < content_length) {
          n = read(fd, req->body + total_read, content_length - total_read);
          if (n <= 0) {
            break;
          }
          total_read += n;
        }
        req->body[total_read] = '\0';
      }
    }
  }

  return req;
}

const char* http_request_get_route_param(const http_request_t* req,
                                         const char* key) {
  if (req == NULL || req->route_params == NULL || key == NULL) {
    return NULL;
  }

  route_param_t* current = req->route_params->head;
  while (current != NULL) {
    if (strcmp(current->key, key) == 0) {
      return current->value;
    }
    current = current->next;
  }

  return NULL;
}

int http_request_set_route_param(http_request_t* req, const char* key,
                                 const char* value) {
  if (req == NULL || req->route_params == NULL || key == NULL ||
      value == NULL) {
    return -1;
  }

  // Check if parameter already exists
  route_param_t* current = req->route_params->head;
  while (current != NULL) {
    if (strcmp(current->key, key) == 0) {
      // Update existing parameter
      free(current->value);
      current->value = string_dup(value);
      return current->value != NULL ? 0 : -1;
    }
    current = current->next;
  }

  // Create new parameter
  route_param_t* new_param = (route_param_t*)malloc(sizeof(route_param_t));
  if (new_param == NULL) {
    return -1;
  }

  new_param->key = string_dup(key);
  new_param->value = string_dup(value);
  if (new_param->key == NULL || new_param->value == NULL) {
    free(new_param->key);
    free(new_param->value);
    free(new_param);
    return -1;
  }

  new_param->next = req->route_params->head;
  req->route_params->head = new_param;

  return 0;
}

void http_request_destroy(http_request_t* req) {
  if (req == NULL) {
    return;
  }

  free(req->method);
  free(req->path);
  free(req->version);
  free(req->body);

  if (req->headers != NULL) {
    http_headers_destroy(req->headers);
  }
  if (req->cookies != NULL) {
    cookies_destroy(req->cookies);
  }
  if (req->query_params != NULL) {
    query_params_destroy(req->query_params);
  }
  if (req->route_params != NULL) {
    route_params_destroy(req->route_params);
  }

  free(req);
}
