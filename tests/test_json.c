/**
 * @file test_json.c
 * @brief Tests for JSON utilities
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <httpserver/json_util.h>

static void test_json_parse_and_stringify(void) {
  const char* json_str = "{\"name\":\"John\",\"age\":30}";
  cJSON* json = json_parse(json_str);
  assert(json != NULL);

  const char* name = json_get_string(json, "name");
  assert(name != NULL);
  assert(strcmp(name, "John") == 0);

  int age = json_get_int(json, "age", 0);
  assert(age == 30);

  char* serialized = json_stringify(json);
  assert(serialized != NULL);
  assert(strstr(serialized, "John") != NULL);
  free(serialized);

  cJSON_Delete(json);
  printf("test_json_parse_and_stringify: PASSED\n");
}

static void test_json_create_and_add(void) {
  cJSON* json = json_create_object();
  assert(json != NULL);

  assert(json_add_string(json, "name", "Jane") == 0);
  assert(json_add_int(json, "age", 25) == 0);
  assert(json_add_bool(json, "active", 1) == 0);

  const char* name = json_get_string(json, "name");
  assert(name != NULL);
  assert(strcmp(name, "Jane") == 0);

  int age = json_get_int(json, "age", 0);
  assert(age == 25);

  int active = json_get_bool(json, "active", 0);
  assert(active == 1);

  cJSON_Delete(json);
  printf("test_json_create_and_add: PASSED\n");
}

int main(void) {
  test_json_parse_and_stringify();
  test_json_create_and_add();
  printf("All JSON tests passed!\n");
  return 0;
}
