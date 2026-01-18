/**
 * @file response.c
 * @brief Implementation of HTTP response building
 */

#include <ctype.h>
#include <fcntl.h>
#include <httpserver/cookie.h>
#include <httpserver/http_parser.h>
#include <httpserver/response.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sendfile.h>
#include <sys/stat.h>
#include <unistd.h>

#include "utils.h"

http_response_t* http_response_create(void) {
  http_response_t* res = (http_response_t*)malloc(sizeof(http_response_t));
  if (res == NULL) {
    return NULL;
  }

  res->status_code = 200;
  res->headers = http_headers_create();
  res->cookies = cookies_create();
  res->body = NULL;
  res->response_sent = 0;

  if (res->headers == NULL || res->cookies == NULL) {
    http_response_destroy(res);
    return NULL;
  }

  return res;
}

void http_response_set_status(http_response_t* res, int code) {
  if (res != NULL) {
    res->status_code = code;
  }
}

int http_response_set_header(http_response_t* res, const char* key,
                             const char* value) {
  if (res == NULL || key == NULL || value == NULL) {
    return -1;
  }
  return http_headers_set(res->headers, key, value);
}

int http_response_set_body(http_response_t* res, const char* body) {
  if (res == NULL) {
    return -1;
  }

  free(res->body);
  if (body == NULL) {
    res->body = NULL;
    return 0;
  }

  res->body = string_dup(body);
  if (res->body == NULL) {
    return -1;
  }

  // Set Content-Length header
  char length_str[32];
  snprintf(length_str, sizeof(length_str), "%zu", strlen(res->body));
  http_response_set_header(res, "Content-Length", length_str);

  return 0;
}

int http_response_set_cookie(http_response_t* res, const char* name,
                             const char* value, const cookie_attrs_t* attrs) {
  if (res == NULL || name == NULL || value == NULL) {
    return -1;
  }

  char* set_cookie_str = cookie_build_set_cookie(name, value, attrs);
  if (set_cookie_str == NULL) {
    return -1;
  }

  // Add Set-Cookie header
  // Note: Multiple Set-Cookie headers are allowed, so we use numbered keys
  // internally: "Set-Cookie-0", "Set-Cookie-1", etc.
  // They will all be output as "Set-Cookie:" in the HTTP response
  int count = 0;
  char header_key[64];

  // Find next available numbered slot
  // Check both "Set-Cookie" (legacy, without number) and "Set-Cookie-N"
  // (numbered) If "Set-Cookie" exists, we start from 1, otherwise from 0
  if (http_headers_get(res->headers, "Set-Cookie") != NULL) {
    count = 1;  // Skip 0 if plain "Set-Cookie" exists
  }

  // Find next available slot
  while (1) {
    snprintf(header_key, sizeof(header_key), "Set-Cookie-%d", count);
    if (http_headers_get(res->headers, header_key) == NULL) {
      break;
    }
    count++;
  }

  // Always use numbered key to ensure uniqueness
  snprintf(header_key, sizeof(header_key), "Set-Cookie-%d", count);

  int result = http_response_set_header(res, header_key, set_cookie_str);
  free(set_cookie_str);
  return result;
}

char* http_response_to_string(const http_response_t* res) {
  if (res == NULL) {
    return NULL;
  }

  // Calculate required size
  size_t size = 256;  // Status line + basic headers
  if (res->body != NULL) {
    size += strlen(res->body);
  }

  // Add header sizes
  http_header_t* header = res->headers->head;
  while (header != NULL) {
    size += strlen(header->key) + strlen(header->value) + 10;
    header = header->next;
  }

  char* result = (char*)malloc(size);
  if (result == NULL) {
    return NULL;
  }

  // Build status line
  const char* status_msg = http_status_message(res->status_code);
  int pos = snprintf(result, size, "HTTP/1.1 %d %s\r\n", res->status_code,
                     status_msg);

  // Add headers
  header = res->headers->head;
  while (header != NULL) {
    // Handle Set-Cookie headers specially
    if (string_starts_with(header->key, "Set-Cookie")) {
      pos += snprintf(result + pos, size - pos, "Set-Cookie: %s\r\n",
                      header->value);
    } else {
      pos += snprintf(result + pos, size - pos, "%s: %s\r\n", header->key,
                      header->value);
    }
    header = header->next;
  }

  // Add cookies from cookies collection
  cookie_t* cookie = res->cookies->head;
  while (cookie != NULL) {
    char* set_cookie_str =
        cookie_build_set_cookie(cookie->name, cookie->value, NULL);
    if (set_cookie_str != NULL) {
      pos += snprintf(result + pos, size - pos, "Set-Cookie: %s\r\n",
                      set_cookie_str);
      free(set_cookie_str);
    }
    cookie = cookie->next;
  }

  // End headers
  pos += snprintf(result + pos, size - pos, "\r\n");

  // Add body
  if (res->body != NULL) {
    pos += snprintf(result + pos, size - pos, "%s", res->body);
  }

  return result;
}

void http_response_destroy(http_response_t* res) {
  if (res == NULL) {
    return;
  }

  free(res->body);
  if (res->headers != NULL) {
    http_headers_destroy(res->headers);
  }
  if (res->cookies != NULL) {
    cookies_destroy(res->cookies);
  }

  free(res);
}

const char* http_response_get_mime_type(const char* filepath) {
  if (filepath == NULL) {
    return "application/octet-stream";
  }

  // Find file extension
  const char* ext = strrchr(filepath, '.');
  if (ext == NULL) {
    return "application/octet-stream";
  }
  ext++;  // Skip the dot

  // Convert to lowercase for comparison
  char ext_lower[32];
  size_t ext_len = strlen(ext);
  if (ext_len >= sizeof(ext_lower)) {
    ext_len = sizeof(ext_lower) - 1;
  }
  for (size_t i = 0; i < ext_len; i++) {
    ext_lower[i] = (char)tolower((unsigned char)ext[i]);
  }
  ext_lower[ext_len] = '\0';

  // MIME type mapping
  if (strcmp(ext_lower, "html") == 0 || strcmp(ext_lower, "htm") == 0) {
    return "text/html";
  }
  if (strcmp(ext_lower, "css") == 0) {
    return "text/css";
  }
  if (strcmp(ext_lower, "js") == 0 || strcmp(ext_lower, "javascript") == 0) {
    return "application/javascript";
  }
  if (strcmp(ext_lower, "json") == 0) {
    return "application/json";
  }
  if (strcmp(ext_lower, "xml") == 0) {
    return "application/xml";
  }
  if (strcmp(ext_lower, "txt") == 0) {
    return "text/plain";
  }
  if (strcmp(ext_lower, "png") == 0) {
    return "image/png";
  }
  if (strcmp(ext_lower, "jpg") == 0 || strcmp(ext_lower, "jpeg") == 0) {
    return "image/jpeg";
  }
  if (strcmp(ext_lower, "gif") == 0) {
    return "image/gif";
  }
  if (strcmp(ext_lower, "svg") == 0) {
    return "image/svg+xml";
  }
  if (strcmp(ext_lower, "ico") == 0) {
    return "image/x-icon";
  }
  if (strcmp(ext_lower, "pdf") == 0) {
    return "application/pdf";
  }
  if (strcmp(ext_lower, "zip") == 0) {
    return "application/zip";
  }

  return "application/octet-stream";
}

int http_response_send_file(http_response_t* res, int client_fd,
                            const char* filepath) {
  if (res == NULL || client_fd < 0 || filepath == NULL) {
    return -1;
  }

  // Open file
  int file_fd = open(filepath, O_RDONLY);
  if (file_fd < 0) {
    return -1;
  }

  // Get file size
  struct stat file_stat;
  if (fstat(file_fd, &file_stat) < 0) {
    close(file_fd);
    return -1;
  }

  off_t file_size = file_stat.st_size;

  // Set Content-Type header
  const char* mime_type = http_response_get_mime_type(filepath);
  http_response_set_header(res, "Content-Type", mime_type);

  // Set Content-Length header
  char length_str[32];
  snprintf(length_str, sizeof(length_str), "%ld", (long)file_size);
  http_response_set_header(res, "Content-Length", length_str);

  // Build and send HTTP headers
  char* headers_str = http_response_to_string(res);
  if (headers_str == NULL) {
    close(file_fd);
    return -1;
  }

  // Send headers
  ssize_t headers_len = strlen(headers_str);
  ssize_t sent = write(client_fd, headers_str, headers_len);
  free(headers_str);

  if (sent != headers_len) {
    close(file_fd);
    return -1;
  }

  // Send file using sendfile (zero-copy)
  off_t offset = 0;
  ssize_t total_sent = 0;
  while (total_sent < file_size) {
    ssize_t sent_bytes =
        sendfile(client_fd, file_fd, &offset, file_size - total_sent);
    if (sent_bytes < 0) {
      close(file_fd);
      return -1;
    }
    if (sent_bytes == 0) {
      break;  // EOF
    }
    total_sent += sent_bytes;
  }

  close(file_fd);
  
  // Mark response as sent
  res->response_sent = 1;
  
  return 0;
}
