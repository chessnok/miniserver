/**
 * @file http_parser.c
 * @brief Implementation of HTTP parsing utilities
 */

#include <ctype.h>
#include <httpserver/http_parser.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "utils.h"

int http_parse_request_line(const char* line, char** method, char** path,
                            char** version) {
  if (line == NULL || method == NULL || path == NULL || version == NULL) {
    return -1;
  }

  // Find spaces
  const char* space1 = strchr(line, ' ');
  if (space1 == NULL) {
    return -1;
  }
  const char* space2 = strchr(space1 + 1, ' ');
  if (space2 == NULL) {
    return -1;
  }

  // Extract method
  size_t method_len = space1 - line;
  *method = (char*)malloc(method_len + 1);
  if (*method == NULL) {
    return -1;
  }
  memcpy(*method, line, method_len);
  (*method)[method_len] = '\0';

  // Extract path
  size_t path_len = space2 - (space1 + 1);
  *path = (char*)malloc(path_len + 1);
  if (*path == NULL) {
    free(*method);
    return -1;
  }
  memcpy(*path, space1 + 1, path_len);
  (*path)[path_len] = '\0';

  // Extract version (skip trailing \r\n if present)
  const char* version_start = space2 + 1;
  size_t version_len = strlen(version_start);
  if (version_len > 0 && version_start[version_len - 1] == '\n') {
    version_len--;
  }
  if (version_len > 0 && version_start[version_len - 1] == '\r') {
    version_len--;
  }

  *version = (char*)malloc(version_len + 1);
  if (*version == NULL) {
    free(*method);
    free(*path);
    return -1;
  }
  memcpy(*version, version_start, version_len);
  (*version)[version_len] = '\0';

  return 0;
}

int http_parse_header_line(const char* line, char** key, char** value) {
  if (line == NULL || key == NULL || value == NULL) {
    return -1;
  }

  // Find colon
  const char* colon = strchr(line, ':');
  if (colon == NULL) {
    return -1;
  }

  // Extract key
  size_t key_len = colon - line;
  *key = (char*)malloc(key_len + 1);
  if (*key == NULL) {
    return -1;
  }
  memcpy(*key, line, key_len);
  (*key)[key_len] = '\0';
  string_trim(*key);
  string_tolower(*key);

  // Extract value (skip colon and whitespace)
  const char* value_start = colon + 1;
  while (isspace((unsigned char)*value_start)) {
    value_start++;
  }

  // Remove trailing \r\n if present
  size_t value_len = strlen(value_start);
  if (value_len > 0 && value_start[value_len - 1] == '\n') {
    value_len--;
  }
  if (value_len > 0 && value_start[value_len - 1] == '\r') {
    value_len--;
  }

  *value = (char*)malloc(value_len + 1);
  if (*value == NULL) {
    free(*key);
    return -1;
  }
  memcpy(*value, value_start, value_len);
  (*value)[value_len] = '\0';

  return 0;
}

char* url_decode(const char* encoded) {
  if (encoded == NULL) {
    return NULL;
  }

  size_t len = strlen(encoded);
  char* decoded = (char*)malloc(len + 1);
  if (decoded == NULL) {
    return NULL;
  }

  size_t j = 0;
  for (size_t i = 0; i < len; i++) {
    if (encoded[i] == '%' && i + 2 < len) {
      char hex[3] = {encoded[i + 1], encoded[i + 2], '\0'};
      int value;
      if (sscanf(hex, "%x", &value) == 1) {
        decoded[j++] = (char)value;
        i += 2;
      } else {
        decoded[j++] = encoded[i];
      }
    } else if (encoded[i] == '+') {
      decoded[j++] = ' ';
    } else {
      decoded[j++] = encoded[i];
    }
  }
  decoded[j] = '\0';

  return decoded;
}

char* url_encode(const char* str) {
  if (str == NULL) {
    return NULL;
  }

  size_t len = strlen(str);
  // Worst case: every character is encoded to 3 characters
  char* encoded = (char*)malloc(len * 3 + 1);
  if (encoded == NULL) {
    return NULL;
  }

  size_t j = 0;
  for (size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)str[i];
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded[j++] = (char)c;
    } else if (c == ' ') {
      encoded[j++] = '+';
    } else {
      sprintf(encoded + j, "%%%02X", c);
      j += 3;
    }
  }
  encoded[j] = '\0';

  return encoded;
}

const char* http_status_message(int code) {
  switch (code) {
    case 200:
      return "OK";
    case 201:
      return "Created";
    case 204:
      return "No Content";
    case 400:
      return "Bad Request";
    case 401:
      return "Unauthorized";
    case 403:
      return "Forbidden";
    case 404:
      return "Not Found";
    case 405:
      return "Method Not Allowed";
    case 500:
      return "Internal Server Error";
    case 501:
      return "Not Implemented";
    default:
      return "Unknown";
  }
}

ssize_t read_line(int fd, char* buffer, size_t size) {
  if (buffer == NULL || size == 0) {
    return -1;
  }

  size_t pos = 0;
  char c;

  while (pos < size - 1) {
    ssize_t n = read(fd, &c, 1);
    if (n <= 0) {
      if (pos == 0) {
        return n;  // EOF or error
      }
      break;  // Partial line read
    }

    buffer[pos++] = c;

    if (c == '\n') {
      break;
    }
  }

  buffer[pos] = '\0';
  return (ssize_t)pos;
}
