/**
 * @file query.c
 * @brief Implementation of query parameter parsing
 */

#include <httpserver/http_parser.h>
#include <httpserver/query.h>
#include <stdlib.h>
#include <string.h>

#include "utils.h"

query_params_t* query_params_create(void) {
  query_params_t* params = (query_params_t*)malloc(sizeof(query_params_t));
  if (params == NULL) {
    return NULL;
  }
  params->head = NULL;
  return params;
}

query_params_t* query_params_parse(const char* query_string) {
  if (query_string == NULL || *query_string == '\0') {
    return query_params_create();
  }

  query_params_t* params = query_params_create();
  if (params == NULL) {
    return NULL;
  }

  // Split by &
  int count = 0;
  char** pairs = string_split(query_string, '&', &count);
  if (pairs == NULL) {
    query_params_destroy(params);
    return NULL;
  }

  for (int i = 0; i < count; i++) {
    // Split by =
    int pair_count = 0;
    char** key_value = string_split(pairs[i], '=', &pair_count);
    if (key_value == NULL || pair_count < 1) {
      continue;
    }

    char* key = url_decode(key_value[0]);
    char* value = pair_count > 1 ? url_decode(key_value[1]) : string_dup("");

    if (key != NULL && value != NULL) {
      query_params_set(params, key, value);
    }

    free(key);
    free(value);
    string_split_free(key_value, pair_count);
  }

  string_split_free(pairs, count);
  return params;
}

const char* query_params_get(const query_params_t* params, const char* key) {
  if (params == NULL || key == NULL) {
    return NULL;
  }

  query_param_t* current = params->head;
  while (current != NULL) {
    if (strcmp(current->key, key) == 0) {
      return current->value;
    }
    current = current->next;
  }

  return NULL;
}

int query_params_set(query_params_t* params, const char* key,
                     const char* value) {
  if (params == NULL || key == NULL || value == NULL) {
    return -1;
  }

  // Check if parameter already exists
  query_param_t* current = params->head;
  while (current != NULL) {
    if (strcmp(current->key, key) == 0) {
      // Update existing parameter
      free(current->value);
      current->value = string_dup(value);
      return current->value != NULL ? 0 : -1;
    }
    current = current->next;
  }

  // Create new parameter
  query_param_t* new_param = (query_param_t*)malloc(sizeof(query_param_t));
  if (new_param == NULL) {
    return -1;
  }

  new_param->key = string_dup(key);
  new_param->value = string_dup(value);
  if (new_param->key == NULL || new_param->value == NULL) {
    free(new_param->key);
    free(new_param->value);
    free(new_param);
    return -1;
  }

  new_param->next = params->head;
  params->head = new_param;

  return 0;
}

void query_params_destroy(query_params_t* params) {
  if (params == NULL) {
    return;
  }

  query_param_t* current = params->head;
  while (current != NULL) {
    query_param_t* next = current->next;
    free(current->key);
    free(current->value);
    free(current);
    current = next;
  }

  free(params);
}
