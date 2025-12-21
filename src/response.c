/**
 * @file response.c
 * @brief Implementation of HTTP response building
 */

#include <httpserver/cookie.h>
#include <httpserver/http_parser.h>
#include <httpserver/response.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
