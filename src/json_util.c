/**
 * @file json_util.c
 * @brief Implementation of JSON utilities
 */

#include <httpserver/json_util.h>
#include <stdlib.h>
#include <string.h>

cJSON* json_parse(const char* json_string) {
  if (json_string == NULL) {
    return NULL;
  }
  return cJSON_Parse(json_string);
}

char* json_stringify(const cJSON* json) {
  if (json == NULL) {
    return NULL;
  }
  char* str = cJSON_Print(json);
  return str;
}

const char* json_get_string(const cJSON* json, const char* key) {
  if (json == NULL || key == NULL) {
    return NULL;
  }
  cJSON* item = cJSON_GetObjectItemCaseSensitive(json, key);
  if (item == NULL || !cJSON_IsString(item)) {
    return NULL;
  }
  return item->valuestring;
}

int json_get_int(const cJSON* json, const char* key, int default_value) {
  if (json == NULL || key == NULL) {
    return default_value;
  }
  cJSON* item = cJSON_GetObjectItemCaseSensitive(json, key);
  if (item == NULL || !cJSON_IsNumber(item)) {
    return default_value;
  }
  return item->valueint;
}

double json_get_double(const cJSON* json, const char* key,
                       double default_value) {
  if (json == NULL || key == NULL) {
    return default_value;
  }
  cJSON* item = cJSON_GetObjectItemCaseSensitive(json, key);
  if (item == NULL || !cJSON_IsNumber(item)) {
    return default_value;
  }
  return item->valuedouble;
}

int json_get_bool(const cJSON* json, const char* key, int default_value) {
  if (json == NULL || key == NULL) {
    return default_value;
  }
  cJSON* item = cJSON_GetObjectItemCaseSensitive(json, key);
  if (item == NULL || !cJSON_IsBool(item)) {
    return default_value;
  }
  return cJSON_IsTrue(item) ? 1 : 0;
}

cJSON* json_create_object(void) { return cJSON_CreateObject(); }

int json_add_string(cJSON* json, const char* key, const char* value) {
  if (json == NULL || key == NULL || value == NULL) {
    return -1;
  }
  cJSON* item = cJSON_CreateString(value);
  if (item == NULL) {
    return -1;
  }
  if (cJSON_AddItemToObject(json, key, item) == 0) {
    cJSON_Delete(item);
    return -1;
  }
  return 0;
}

int json_add_int(cJSON* json, const char* key, int value) {
  if (json == NULL || key == NULL) {
    return -1;
  }
  cJSON* item = cJSON_CreateNumber(value);
  if (item == NULL) {
    return -1;
  }
  if (cJSON_AddItemToObject(json, key, item) == 0) {
    cJSON_Delete(item);
    return -1;
  }
  return 0;
}

int json_add_double(cJSON* json, const char* key, double value) {
  if (json == NULL || key == NULL) {
    return -1;
  }
  cJSON* item = cJSON_CreateNumber(value);
  if (item == NULL) {
    return -1;
  }
  if (cJSON_AddItemToObject(json, key, item) == 0) {
    cJSON_Delete(item);
    return -1;
  }
  return 0;
}

int json_add_bool(cJSON* json, const char* key, int value) {
  if (json == NULL || key == NULL) {
    return -1;
  }
  cJSON* item = cJSON_CreateBool(value ? 1 : 0);
  if (item == NULL) {
    return -1;
  }
  if (cJSON_AddItemToObject(json, key, item) == 0) {
    cJSON_Delete(item);
    return -1;
  }
  return 0;
}
