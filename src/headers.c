/**
 * @file headers.c
 * @brief Implementation of HTTP headers data structure
 */

#include <httpserver/headers.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

http_headers_t* http_headers_create(void) {
  http_headers_t* headers = (http_headers_t*)malloc(sizeof(http_headers_t));
  if (headers == NULL) {
    return NULL;
  }
  headers->head = NULL;
  return headers;
}

int http_headers_set(http_headers_t* headers, const char* key,
                     const char* value) {
  if (headers == NULL || key == NULL || value == NULL) {
    return -1;
  }

  // Check if header already exists
  http_header_t* current = headers->head;
  char* key_lower = string_dup(key);
  if (key_lower == NULL) {
    return -1;
  }
  string_tolower(key_lower);

  while (current != NULL) {
    char* current_key_lower = string_dup(current->key);
    if (current_key_lower != NULL) {
      string_tolower(current_key_lower);
      if (strcmp(current_key_lower, key_lower) == 0) {
        // Update existing header
        free(current_key_lower);
        free(key_lower);
        free(current->value);
        current->value = string_dup(value);
        return current->value != NULL ? 0 : -1;
      }
      free(current_key_lower);
    }
    current = current->next;
  }

  free(key_lower);

  // Create new header
  http_header_t* new_header = (http_header_t*)malloc(sizeof(http_header_t));
  if (new_header == NULL) {
    return -1;
  }

  new_header->key = string_dup(key);
  new_header->value = string_dup(value);
  if (new_header->key == NULL || new_header->value == NULL) {
    free(new_header->key);
    free(new_header->value);
    free(new_header);
    return -1;
  }

  new_header->next = headers->head;
  headers->head = new_header;

  return 0;
}

const char* http_headers_get(const http_headers_t* headers, const char* key) {
  if (headers == NULL || key == NULL) {
    return NULL;
  }

  char* key_lower = string_dup(key);
  if (key_lower == NULL) {
    return NULL;
  }
  string_tolower(key_lower);

  http_header_t* current = headers->head;
  while (current != NULL) {
    char* current_key_lower = string_dup(current->key);
    if (current_key_lower != NULL) {
      string_tolower(current_key_lower);
      if (strcmp(current_key_lower, key_lower) == 0) {
        free(current_key_lower);
        free(key_lower);
        return current->value;
      }
      free(current_key_lower);
    }
    current = current->next;
  }

  free(key_lower);
  return NULL;
}

int http_headers_remove(http_headers_t* headers, const char* key) {
  if (headers == NULL || key == NULL) {
    return -1;
  }

  char* key_lower = string_dup(key);
  if (key_lower == NULL) {
    return -1;
  }
  string_tolower(key_lower);

  http_header_t* current = headers->head;
  http_header_t* prev = NULL;

  while (current != NULL) {
    char* current_key_lower = string_dup(current->key);
    if (current_key_lower != NULL) {
      string_tolower(current_key_lower);
      if (strcmp(current_key_lower, key_lower) == 0) {
        free(current_key_lower);
        free(key_lower);

        // Remove header
        if (prev == NULL) {
          headers->head = current->next;
        } else {
          prev->next = current->next;
        }

        free(current->key);
        free(current->value);
        free(current);
        return 0;
      }
      free(current_key_lower);
    }
    prev = current;
    current = current->next;
  }

  free(key_lower);
  return -1;
}

void http_headers_destroy(http_headers_t* headers) {
  if (headers == NULL) {
    return;
  }

  http_header_t* current = headers->head;
  while (current != NULL) {
    http_header_t* next = current->next;
    free(current->key);
    free(current->value);
    free(current);
    current = next;
  }

  free(headers);
}
