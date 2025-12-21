/**
 * @file headers.h
 * @brief HTTP headers data structure
 */

#ifndef HTTPSERVER_HEADERS_H
#define HTTPSERVER_HEADERS_H

/**
 * @brief HTTP header entry
 */
typedef struct http_header {
  char* key;
  char* value;
  struct http_header* next;
} http_header_t;

/**
 * @brief HTTP headers collection
 */
typedef struct {
  http_header_t* head;
} http_headers_t;

/**
 * @brief Create a new headers collection
 * @return New headers collection, or NULL on failure
 */
http_headers_t* http_headers_create(void);

/**
 * @brief Add or update a header
 * @param headers Headers collection
 * @param key Header key
 * @param value Header value
 * @return 0 on success, -1 on failure
 */
int http_headers_set(http_headers_t* headers, const char* key,
                     const char* value);

/**
 * @brief Get a header value by key
 * @param headers Headers collection
 * @param key Header key (case-insensitive)
 * @return Header value, or NULL if not found
 */
const char* http_headers_get(const http_headers_t* headers, const char* key);

/**
 * @brief Remove a header
 * @param headers Headers collection
 * @param key Header key to remove
 * @return 0 on success, -1 if not found
 */
int http_headers_remove(http_headers_t* headers, const char* key);

/**
 * @brief Destroy headers collection and free memory
 * @param headers Headers collection to destroy
 */
void http_headers_destroy(http_headers_t* headers);

#endif  // HTTPSERVER_HEADERS_H
