/**
 * @file utils.c
 * @brief Implementation of utility functions
 */

#include "utils.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

char* string_dup(const char* str) {
  if (str == NULL) {
    return NULL;
  }
  size_t len = strlen(str) + 1;
  char* copy = (char*)malloc(len);
  if (copy == NULL) {
    return NULL;
  }
  memcpy(copy, str, len);
  return copy;
}

char* string_trim(char* str) {
  if (str == NULL) {
    return NULL;
  }

  // Trim leading whitespace
  char* start = str;
  while (isspace((unsigned char)*start)) {
    start++;
  }

  // Trim trailing whitespace
  char* end = str + strlen(str) - 1;
  while (end > start && isspace((unsigned char)*end)) {
    end--;
  }
  *(end + 1) = '\0';

  // Move trimmed string to beginning if needed
  if (start != str) {
    memmove(str, start, end - start + 2);
  }

  return str;
}

char* string_tolower(char* str) {
  if (str == NULL) {
    return NULL;
  }
  for (char* p = str; *p; p++) {
    *p = (char)tolower((unsigned char)*p);
  }
  return str;
}

int string_starts_with(const char* str, const char* prefix) {
  if (str == NULL || prefix == NULL) {
    return 0;
  }
  size_t prefix_len = strlen(prefix);
  return strncmp(str, prefix, prefix_len) == 0;
}

char* string_find_char(const char* str, char c) {
  if (str == NULL) {
    return NULL;
  }
  return strchr(str, c);
}

char** string_split(const char* str, char delim, int* count) {
  if (str == NULL || count == NULL) {
    return NULL;
  }

  *count = 0;
  if (*str == '\0') {
    return NULL;
  }

  // Count tokens
  const char* p = str;
  while (*p) {
    if (*p == delim) {
      (*count)++;
    }
    p++;
  }
  (*count)++;  // Last token

  // Allocate array
  char** tokens = (char**)malloc(sizeof(char*) * (*count));
  if (tokens == NULL) {
    return NULL;
  }

  // Split string
  int idx = 0;
  const char* start = str;
  p = str;
  while (*p) {
    if (*p == delim) {
      size_t len = p - start;
      tokens[idx] = (char*)malloc(len + 1);
      if (tokens[idx] == NULL) {
        // Free already allocated tokens
        for (int i = 0; i < idx; i++) {
          free(tokens[i]);
        }
        free(tokens);
        return NULL;
      }
      memcpy(tokens[idx], start, len);
      tokens[idx][len] = '\0';
      idx++;
      start = p + 1;
    }
    p++;
  }

  // Last token
  size_t len = p - start;
  tokens[idx] = (char*)malloc(len + 1);
  if (tokens[idx] == NULL) {
    for (int i = 0; i < idx; i++) {
      free(tokens[i]);
    }
    free(tokens);
    return NULL;
  }
  memcpy(tokens[idx], start, len);
  tokens[idx][len] = '\0';

  return tokens;
}

void string_split_free(char** tokens, int count) {
  if (tokens == NULL) {
    return;
  }
  for (int i = 0; i < count; i++) {
    free(tokens[i]);
  }
  free(tokens);
}
