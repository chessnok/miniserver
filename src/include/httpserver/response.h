/**
 * @file response.h
 * @brief HTTP response building
 */

#ifndef HTTPSERVER_RESPONSE_H
#define HTTPSERVER_RESPONSE_H

#include "cookie.h"
#include "headers.h"

/**
 * @brief HTTP response structure
 */
typedef struct {
  int status_code;
  http_headers_t* headers;
  cookies_t* cookies;  // Cookies to set in response
  char* body;
  int response_sent;  // Flag: 1 if response was already sent (e.g., via sendfile)
} http_response_t;

/**
 * @brief Create a new HTTP response
 * @return New response, or NULL on failure
 */
http_response_t* http_response_create(void);

/**
 * @brief Set HTTP status code
 * @param res HTTP response
 * @param code Status code
 */
void http_response_set_status(http_response_t* res, int code);

/**
 * @brief Set HTTP header
 * @param res HTTP response
 * @param key Header key
 * @param value Header value
 * @return 0 on success, -1 on failure
 */
int http_response_set_header(http_response_t* res, const char* key,
                             const char* value);

/**
 * @brief Set response body
 * @param res HTTP response
 * @param body Body content
 * @return 0 on success, -1 on failure
 */
int http_response_set_body(http_response_t* res, const char* body);

/**
 * @brief Set cookie in response
 * @param res HTTP response
 * @param name Cookie name
 * @param value Cookie value
 * @param attrs Cookie attributes (can be NULL)
 * @return 0 on success, -1 on failure
 */
int http_response_set_cookie(http_response_t* res, const char* name,
                             const char* value, const cookie_attrs_t* attrs);

/**
 * @brief Serialize HTTP response to string
 * @param res HTTP response
 * @return HTTP response string (caller must free), or NULL on error
 */
char* http_response_to_string(const http_response_t* res);

/**
 * @brief Destroy HTTP response and free memory
 * @param res Response to destroy
 */
void http_response_destroy(http_response_t* res);

/**
 * @brief Send file using sendfile() (zero-copy)
 * @param res HTTP response
 * @param client_fd Client file descriptor
 * @param filepath Path to file to send
 * @return 0 on success, -1 on failure
 */
int http_response_send_file(http_response_t* res, int client_fd,
                            const char* filepath);

/**
 * @brief Get MIME type based on file extension
 * @param filepath File path
 * @return MIME type string (e.g., "text/html"), or "application/octet-stream" if unknown
 */
const char* http_response_get_mime_type(const char* filepath);

#endif  // HTTPSERVER_RESPONSE_H
