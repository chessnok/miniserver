/**
 * @file reverse_proxy.c
 * @brief Implementation of reverse proxy functionality
 */

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <errno.h>
#include <httpserver/headers.h>
#include <httpserver/http_parser.h>
#include <httpserver/query.h>
#include <httpserver/reverse_proxy.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "utils.h"

/**
 * @brief Log incoming request details
 */
static void log_incoming_request(const http_request_t* req, const reverse_proxy_config_t* config) {
  if (config == NULL || !config->enable_logging || req == NULL) {
    return;
  }

  fprintf(stderr, "[PROXY] Incoming request:\n");
  fprintf(stderr, "  Method: %s\n", req->method ? req->method : "NULL");
  fprintf(stderr, "  Path: %s\n", req->path ? req->path : "NULL");
  
  if (req->query_params != NULL && req->query_params->head != NULL) {
    fprintf(stderr, "  Query params: ");
    query_param_t* param = req->query_params->head;
    int first = 1;
    while (param != NULL) {
      if (!first) fprintf(stderr, "&");
      fprintf(stderr, "%s", param->key);
      if (param->value != NULL && strlen(param->value) > 0) {
        fprintf(stderr, "=%s", param->value);
      }
      param = param->next;
      first = 0;
    }
    fprintf(stderr, "\n");
  }

  if (req->headers != NULL) {
    fprintf(stderr, "  Headers:\n");
    http_header_t* header = req->headers->head;
    while (header != NULL) {
      fprintf(stderr, "    %s: %s\n", header->key, header->value);
      header = header->next;
    }
  }

  if (req->body != NULL && strlen(req->body) > 0) {
    size_t body_len = strlen(req->body);
    fprintf(stderr, "  Body: %zu bytes", body_len);
    if (body_len <= 200) {
      fprintf(stderr, " (%s)\n", req->body);
    } else {
      fprintf(stderr, " (truncated, first 200 chars: %.200s...)\n", req->body);
    }
  }
  fprintf(stderr, "\n");
}

/**
 * @brief Log backend connection attempt
 */
static void log_backend_connection(const reverse_proxy_config_t* config, int success) {
  if (config == NULL || !config->enable_logging) {
    return;
  }

  if (success) {
    fprintf(stderr, "[PROXY] Connected to backend: %s:%d\n", 
            config->backend_host, config->backend_port);
  } else {
    fprintf(stderr, "[PROXY] Failed to connect to backend: %s:%d\n", 
            config->backend_host, config->backend_port);
  }
}

/**
 * @brief Log request being sent to backend
 */
static void log_backend_request(const char* method, const char* path, 
                                const reverse_proxy_config_t* config) {
  if (config == NULL || !config->enable_logging) {
    return;
  }

  fprintf(stderr, "[PROXY] Forwarding to backend:\n");
  fprintf(stderr, "  %s %s HTTP/1.1\n", method ? method : "NULL", path ? path : "NULL");
  fprintf(stderr, "  Backend: %s:%d\n", config->backend_host, config->backend_port);
  if (config->path_prefix != NULL) {
    fprintf(stderr, "  Path prefix removed: %s\n", config->path_prefix);
  }
  fprintf(stderr, "\n");
}

/**
 * @brief Log response from backend
 */
static void log_backend_response(const http_response_t* res, const reverse_proxy_config_t* config) {
  if (config == NULL || !config->enable_logging || res == NULL) {
    return;
  }

  fprintf(stderr, "[PROXY] Response from backend:\n");
  fprintf(stderr, "  Status: %d\n", res->status_code);

  if (res->headers != NULL) {
    fprintf(stderr, "  Headers:\n");
    http_header_t* header = res->headers->head;
    while (header != NULL) {
      fprintf(stderr, "    %s: %s\n", header->key, header->value);
      header = header->next;
    }
  }

  if (res->body != NULL) {
    size_t body_len = strlen(res->body);
    fprintf(stderr, "  Body: %zu bytes", body_len);
    if (body_len <= 200) {
      fprintf(stderr, " (%s)\n", res->body);
    } else {
      fprintf(stderr, " (truncated, first 200 chars: %.200s...)\n", res->body);
    }
  }
  fprintf(stderr, "\n");
}

reverse_proxy_config_t* reverse_proxy_config_create(const char* backend_host,
                                                    int backend_port,
                                                    int timeout_seconds,
                                                    const char* path_prefix) {
  if (backend_host == NULL || backend_port <= 0) {
    return NULL;
  }

  reverse_proxy_config_t* config =
      (reverse_proxy_config_t*)malloc(sizeof(reverse_proxy_config_t));
  if (config == NULL) {
    return NULL;
  }

  config->backend_host = string_dup(backend_host);
  if (config->backend_host == NULL) {
    free(config);
    return NULL;
  }

  config->backend_port = backend_port;
  config->timeout_seconds = timeout_seconds > 0 ? timeout_seconds : 5;
  config->enable_logging = 0;  // Disabled by default

  if (path_prefix != NULL) {
    config->path_prefix = string_dup(path_prefix);
    if (config->path_prefix == NULL) {
      free(config->backend_host);
      free(config);
      return NULL;
    }
  } else {
    config->path_prefix = NULL;
  }

  return config;
}

void reverse_proxy_config_destroy(reverse_proxy_config_t* config) {
  if (config == NULL) {
    return;
  }

  free(config->backend_host);
  free(config->path_prefix);
  free(config);
}

void reverse_proxy_config_set_logging(reverse_proxy_config_t* config, int enable) {
  if (config == NULL) {
    return;
  }
  config->enable_logging = enable ? 1 : 0;
}

static int connect_to_backend(const char* host, int port, int timeout_seconds) {
  struct addrinfo hints;
  struct addrinfo* result = NULL;
  struct addrinfo* rp = NULL;
  int sockfd = -1;

  memset(&hints, 0, sizeof(struct addrinfo));
  hints.ai_family = AF_UNSPEC;  // Allow IPv4 or IPv6
  hints.ai_socktype = SOCK_STREAM;

  char port_str[16];
  snprintf(port_str, sizeof(port_str), "%d", port);

  int ret = getaddrinfo(host, port_str, &hints, &result);
  if (ret != 0) {
    return -1;
  }

  // Try each address until one succeeds
  for (rp = result; rp != NULL; rp = rp->ai_next) {
    sockfd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (sockfd < 0) {
      continue;
    }

    // Set socket timeout
    struct timeval timeout;
    timeout.tv_sec = timeout_seconds;
    timeout.tv_usec = 0;
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout,
                   sizeof(timeout)) < 0) {
      close(sockfd);
      continue;
    }
    if (setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout,
                   sizeof(timeout)) < 0) {
      close(sockfd);
      continue;
    }

    if (connect(sockfd, rp->ai_addr, rp->ai_addrlen) == 0) {
      break;  // Success
    }

    close(sockfd);
    sockfd = -1;
  }

  freeaddrinfo(result);

  return sockfd;
}

static char* build_request_line(const http_request_t* req, const char* path_prefix) {
  if (req == NULL || req->method == NULL || req->path == NULL) {
    return NULL;
  }

  // Build request line: METHOD PATH VERSION
  // Include query string if present

  // Remove path prefix if present
  char full_path[512];
  const char* path = req->path;
  
  if (path_prefix != NULL && path_prefix[0] != '\0') {
    size_t prefix_len = strlen(path_prefix);
    if (strncmp(path, path_prefix, prefix_len) == 0) {
      // Skip the prefix
      path += prefix_len;
      // Handle edge cases:
      // 1. If path is empty after removing prefix, use "/"
      // 2. Ensure path starts with / (should already be the case, but be safe)
      if (path[0] == '\0') {
        snprintf(full_path, sizeof(full_path), "/");
      } else {
        // If path doesn't start with /, prepend it
        if (path[0] != '/') {
          snprintf(full_path, sizeof(full_path), "/%s", path);
        } else {
          snprintf(full_path, sizeof(full_path), "%s", path);
        }
      }
    } else {
      // Prefix doesn't match, use original path
      snprintf(full_path, sizeof(full_path), "%s", path);
    }
  } else {
    // No prefix to remove, use original path
    snprintf(full_path, sizeof(full_path), "%s", path);
  }

  size_t len = strlen(req->method) + strlen(full_path) + 256;  // Extra space for query
  char* request_line = (char*)malloc(len);
  if (request_line == NULL) {
    return NULL;
  }
  
  if (req->query_params != NULL && req->query_params->head != NULL) {
    // Reconstruct query string
    query_param_t* param = req->query_params->head;
    int first = 1;
    while (param != NULL) {
      if (first) {
        strncat(full_path, "?", sizeof(full_path) - strlen(full_path) - 1);
        first = 0;
      } else {
        strncat(full_path, "&", sizeof(full_path) - strlen(full_path) - 1);
      }
      strncat(full_path, param->key, sizeof(full_path) - strlen(full_path) - 1);
      if (param->value != NULL && strlen(param->value) > 0) {
        strncat(full_path, "=", sizeof(full_path) - strlen(full_path) - 1);
        strncat(full_path, param->value, sizeof(full_path) - strlen(full_path) - 1);
      }
      param = param->next;
    }
  }

  snprintf(request_line, len, "%s %s HTTP/1.1\r\n", req->method, full_path);
  return request_line;
}

static char* build_request_headers(const http_request_t* req) {
  if (req == NULL || req->headers == NULL) {
    return NULL;
  }

  // Calculate size needed
  size_t size = 256;
  http_header_t* header = req->headers->head;
  while (header != NULL) {
    size += strlen(header->key) + strlen(header->value) + 10;
    header = header->next;
  }

  char* headers_str = (char*)malloc(size);
  if (headers_str == NULL) {
    return NULL;
  }

  int pos = 0;
  header = req->headers->head;
  while (header != NULL) {
    // Skip certain headers that should not be forwarded
    // Host header should be updated to backend host
    // Connection header should be handled specially
    if (strcasecmp(header->key, "Host") == 0) {
      // Skip original Host header, we'll add our own
    } else if (strcasecmp(header->key, "Connection") == 0) {
      // Use "close" for simplicity
      pos += snprintf(headers_str + pos, size - pos, "Connection: close\r\n");
    } else {
      pos += snprintf(headers_str + pos, size - pos, "%s: %s\r\n",
                      header->key, header->value);
    }
    header = header->next;
  }

  // Add Host header for backend
  if (req->headers->head != NULL) {
    // Extract host from original request or use backend host
    const char* original_host = http_headers_get(req->headers, "Host");
    if (original_host != NULL) {
      pos += snprintf(headers_str + pos, size - pos, "Host: %s\r\n",
                      original_host);
    }
  }

  return headers_str;
}

static int parse_response_status_line(const char* line, int* status_code,
                                      char** status_message) {
  if (line == NULL || status_code == NULL) {
    return -1;
  }

  // Parse: HTTP/1.1 200 OK\r\n
  if (sscanf(line, "HTTP/1.%*d %d", status_code) != 1) {
    return -1;
  }

  // Extract status message
  const char* msg_start = strchr(line, ' ');
  if (msg_start != NULL) {
    msg_start++;  // Skip first space
    msg_start = strchr(msg_start, ' ');
    if (msg_start != NULL) {
      msg_start++;  // Skip second space
      // Find end of message (before \r\n)
      const char* msg_end = strstr(msg_start, "\r\n");
      if (msg_end != NULL) {
        size_t msg_len = msg_end - msg_start;
        *status_message = (char*)malloc(msg_len + 1);
        if (*status_message != NULL) {
          strncpy(*status_message, msg_start, msg_len);
          (*status_message)[msg_len] = '\0';
        }
      }
    }
  }

  return 0;
}

static int read_http_response(int backend_fd, http_response_t* res) {
  if (backend_fd < 0 || res == NULL) {
    return -1;
  }

  char buffer[4096];
  ssize_t n;

  // Read status line
  n = read_line(backend_fd, buffer, sizeof(buffer));
  if (n <= 0) {
    return -1;
  }

  int status_code;
  char* status_message = NULL;
  if (parse_response_status_line(buffer, &status_code, &status_message) !=
      0) {
    return -1;
  }

  http_response_set_status(res, status_code);
  free(status_message);

  // Read headers
  while ((n = read_line(backend_fd, buffer, sizeof(buffer))) > 0) {
    // Empty line indicates end of headers
    if (buffer[0] == '\r' || buffer[0] == '\n' || buffer[0] == '\0') {
      break;
    }

    char* key = NULL;
    char* value = NULL;
    if (http_parse_header_line(buffer, &key, &value) == 0) {
      // Skip certain headers that shouldn't be forwarded
      if (strcasecmp(key, "Connection") != 0 &&
          strcasecmp(key, "Transfer-Encoding") != 0) {
        http_response_set_header(res, key, value);
      }
      free(key);
      free(value);
    }
  }

  // Read body if Content-Length is present
  const char* content_length_str =
      http_headers_get(res->headers, "Content-Length");
  if (content_length_str != NULL) {
    int content_length = atoi(content_length_str);
    if (content_length > 0 && content_length < 10 * 1024 * 1024) {  // Max 10MB
      char* body = (char*)malloc(content_length + 1);
      if (body != NULL) {
        ssize_t total_read = 0;
        while (total_read < content_length) {
          n = read(backend_fd, body + total_read, content_length - total_read);
          if (n <= 0) {
            break;
          }
          total_read += n;
        }
        body[total_read] = '\0';
        http_response_set_body(res, body);
        free(body);
      }
    }
  } else {
    // Try to read chunked encoding or read until EOF (for simplicity)
    // For now, we'll just read a reasonable amount
    size_t max_body_size = 1024 * 1024;  // 1MB max
    char* body = (char*)malloc(max_body_size);
    if (body != NULL) {
      ssize_t total_read = 0;
      while (total_read < (ssize_t)(max_body_size - 1)) {
        n = read(backend_fd, body + total_read, max_body_size - total_read - 1);
        if (n <= 0) {
          break;
        }
        total_read += n;
      }
      body[total_read] = '\0';
      if (total_read > 0) {
        http_response_set_body(res, body);
      }
      free(body);
    }
  }

  return 0;
}

int http_reverse_proxy_forward(http_request_t* req, http_response_t* res,
                                const reverse_proxy_config_t* config) {
  if (req == NULL || res == NULL || config == NULL) {
    return -1;
  }

  // Log incoming request
  log_incoming_request(req, config);

  // Connect to backend server
  int backend_fd =
      connect_to_backend(config->backend_host, config->backend_port,
                         config->timeout_seconds);
  if (backend_fd < 0) {
    log_backend_connection(config, 0);
    http_response_set_status(res, 502);
    http_response_set_body(res, "Bad Gateway: Failed to connect to backend");
    return -1;
  }

  log_backend_connection(config, 1);

  // Build and send request line
  char* request_line = build_request_line(req, config->path_prefix);
  if (request_line == NULL) {
    close(backend_fd);
    return -1;
  }

  // Extract path from request line for logging (format: "METHOD PATH HTTP/1.1\r\n")
  char* path_for_logging = NULL;
  if (request_line != NULL) {
    char* space1 = strchr(request_line, ' ');
    if (space1 != NULL) {
      space1++;
      char* space2 = strchr(space1, ' ');
      if (space2 != NULL) {
        size_t path_len = space2 - space1;
        path_for_logging = (char*)malloc(path_len + 1);
        if (path_for_logging != NULL) {
          strncpy(path_for_logging, space1, path_len);
          path_for_logging[path_len] = '\0';
        }
      }
    }
  }

  // Log request being sent to backend
  log_backend_request(req->method, path_for_logging ? path_for_logging : req->path, config);
  if (path_for_logging != NULL) {
    free(path_for_logging);
  }

  ssize_t sent = write(backend_fd, request_line, strlen(request_line));
  free(request_line);
  if (sent < 0) {
    close(backend_fd);
    return -1;
  }

  // Build and send headers
  char* headers_str = build_request_headers(req);
  if (headers_str == NULL) {
    close(backend_fd);
    return -1;
  }

  sent = write(backend_fd, headers_str, strlen(headers_str));
  free(headers_str);
  if (sent < 0) {
    close(backend_fd);
    return -1;
  }

  // Send body if present
  if (req->body != NULL && strlen(req->body) > 0) {
    const char* content_length_str =
        http_headers_get(req->headers, "Content-Length");
    if (content_length_str != NULL) {
      sent = write(backend_fd, req->body, strlen(req->body));
      if (sent < 0) {
        close(backend_fd);
        return -1;
      }
    }
  }

  // End of request
  sent = write(backend_fd, "\r\n", 2);
  if (sent < 0) {
    close(backend_fd);
    return -1;
  }

  // Read response from backend
  int result = read_http_response(backend_fd, res);

  // Log response from backend
  if (result == 0) {
    log_backend_response(res, config);
  } else {
    if (config->enable_logging) {
      fprintf(stderr, "[PROXY] Failed to read response from backend\n\n");
    }
  }

  close(backend_fd);
  return result;
}

