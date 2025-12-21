/**
 * @file cookie.c
 * @brief Implementation of cookie parsing and management
 */

#include <httpserver/cookie.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

cookies_t* cookies_create(void) {
  cookies_t* cookies = (cookies_t*)malloc(sizeof(cookies_t));
  if (cookies == NULL) {
    return NULL;
  }
  cookies->head = NULL;
  return cookies;
}

cookies_t* cookies_parse(const char* cookie_header) {
  if (cookie_header == NULL || *cookie_header == '\0') {
    return cookies_create();
  }

  cookies_t* cookies = cookies_create();
  if (cookies == NULL) {
    return NULL;
  }

  // Split by semicolon
  int count = 0;
  char** pairs = string_split(cookie_header, ';', &count);
  if (pairs == NULL) {
    cookies_destroy(cookies);
    return NULL;
  }

  for (int i = 0; i < count; i++) {
    // Trim whitespace
    string_trim(pairs[i]);

    // Split by =
    int pair_count = 0;
    char** name_value = string_split(pairs[i], '=', &pair_count);
    if (name_value == NULL || pair_count < 1) {
      continue;
    }

    char* name = string_dup(name_value[0]);
    string_trim(name);
    char* value = pair_count > 1 ? string_dup(name_value[1]) : string_dup("");

    if (name != NULL && value != NULL) {
      cookies_set(cookies, name, value);
    }

    free(name);
    free(value);
    string_split_free(name_value, pair_count);
  }

  string_split_free(pairs, count);
  return cookies;
}

const char* cookies_get(const cookies_t* cookies, const char* name) {
  if (cookies == NULL || name == NULL) {
    return NULL;
  }

  cookie_t* current = cookies->head;
  while (current != NULL) {
    if (strcmp(current->name, name) == 0) {
      return current->value;
    }
    current = current->next;
  }

  return NULL;
}

int cookies_set(cookies_t* cookies, const char* name, const char* value) {
  if (cookies == NULL || name == NULL || value == NULL) {
    return -1;
  }

  // Check if cookie already exists
  cookie_t* current = cookies->head;
  while (current != NULL) {
    if (strcmp(current->name, name) == 0) {
      // Update existing cookie
      free(current->value);
      current->value = string_dup(value);
      return current->value != NULL ? 0 : -1;
    }
    current = current->next;
  }

  // Create new cookie
  cookie_t* new_cookie = (cookie_t*)malloc(sizeof(cookie_t));
  if (new_cookie == NULL) {
    return -1;
  }

  new_cookie->name = string_dup(name);
  new_cookie->value = string_dup(value);
  if (new_cookie->name == NULL || new_cookie->value == NULL) {
    free(new_cookie->name);
    free(new_cookie->value);
    free(new_cookie);
    return -1;
  }

  new_cookie->next = cookies->head;
  cookies->head = new_cookie;

  return 0;
}

char* cookie_build_set_cookie(const char* name, const char* value,
                              const cookie_attrs_t* attrs) {
  if (name == NULL || value == NULL) {
    return NULL;
  }

  // Calculate required size
  size_t size = strlen(name) + strlen(value) + 20;  // Base size
  if (attrs != NULL) {
    if (attrs->expires != NULL) {
      size += strlen(attrs->expires) + 10;
    }
    if (attrs->path != NULL) {
      size += strlen(attrs->path) + 7;
    }
    if (attrs->domain != NULL) {
      size += strlen(attrs->domain) + 9;
    }
    if (attrs->max_age > 0) {
      size += 20;
    }
    if (attrs->secure) {
      size += 8;
    }
    if (attrs->http_only) {
      size += 10;
    }
  }

  char* result = (char*)malloc(size);
  if (result == NULL) {
    return NULL;
  }

  // Build Set-Cookie header
  snprintf(result, size, "%s=%s", name, value);

  if (attrs != NULL) {
    if (attrs->expires != NULL) {
      char temp[256];
      snprintf(temp, sizeof(temp), "; Expires=%s", attrs->expires);
      strcat(result, temp);
    }
    if (attrs->max_age > 0) {
      char temp[32];
      snprintf(temp, sizeof(temp), "; Max-Age=%d", attrs->max_age);
      strcat(result, temp);
    }
    if (attrs->path != NULL) {
      char temp[256];
      snprintf(temp, sizeof(temp), "; Path=%s", attrs->path);
      strcat(result, temp);
    }
    if (attrs->domain != NULL) {
      char temp[256];
      snprintf(temp, sizeof(temp), "; Domain=%s", attrs->domain);
      strcat(result, temp);
    }
    if (attrs->secure) {
      strcat(result, "; Secure");
    }
    if (attrs->http_only) {
      strcat(result, "; HttpOnly");
    }
  }

  return result;
}

void cookies_destroy(cookies_t* cookies) {
  if (cookies == NULL) {
    return;
  }

  cookie_t* current = cookies->head;
  while (current != NULL) {
    cookie_t* next = current->next;
    free(current->name);
    free(current->value);
    free(current);
    current = next;
  }

  free(cookies);
}
