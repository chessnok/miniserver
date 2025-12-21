/**
 * @file http_parser.h
 * @brief Low-level HTTP parsing utilities
 */

#ifndef HTTPSERVER_HTTP_PARSER_H
#define HTTPSERVER_HTTP_PARSER_H

#include <stddef.h>
#include <sys/types.h>

/**
 * @brief Parse HTTP request line (method, path, version)
 * @param line Request line string
 * @param method Output parameter for HTTP method
 * @param path Output parameter for request path
 * @param version Output parameter for HTTP version
 * @return 0 on success, -1 on error
 */
int http_parse_request_line(const char* line, char** method, char** path,
                            char** version);

/**
 * @brief Parse HTTP header line (key: value)
 * @param line Header line string
 * @param key Output parameter for header key
 * @param value Output parameter for header value
 * @return 0 on success, -1 on error
 */
int http_parse_header_line(const char* line, char** key, char** value);

/**
 * @brief URL decode a string
 * @param encoded Encoded string
 * @return Newly allocated decoded string, or NULL on failure
 */
char* url_decode(const char* encoded);

/**
 * @brief URL encode a string
 * @param str String to encode
 * @return Newly allocated encoded string, or NULL on failure
 */
char* url_encode(const char* str);

/**
 * @brief Get HTTP status code message
 * @param code HTTP status code
 * @return Status message string
 */
const char* http_status_message(int code);

/**
 * @brief Read a line from a file descriptor
 * @param fd File descriptor
 * @param buffer Buffer to store the line
 * @param size Buffer size
 * @return Number of bytes read, or -1 on error
 */
ssize_t read_line(int fd, char* buffer, size_t size);

#endif  // HTTPSERVER_HTTP_PARSER_H
