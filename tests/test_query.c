/**
 * @file test_query.c
 * @brief Tests for query parameter parsing
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <httpserver/query.h>

static void test_query_params_parse_simple(void) {
  query_params_t* params = query_params_parse("key1=value1&key2=value2");
  assert(params != NULL);

  const char* val1 = query_params_get(params, "key1");
  assert(val1 != NULL);
  assert(strcmp(val1, "value1") == 0);

  const char* val2 = query_params_get(params, "key2");
  assert(val2 != NULL);
  assert(strcmp(val2, "value2") == 0);

  query_params_destroy(params);
  printf("test_query_params_parse_simple: PASSED\n");
}

static void test_query_params_parse_url_encoded(void) {
  query_params_t* params = query_params_parse("name=John%20Doe&age=30");
  assert(params != NULL);

  const char* name = query_params_get(params, "name");
  assert(name != NULL);
  assert(strcmp(name, "John Doe") == 0);

  query_params_destroy(params);
  printf("test_query_params_parse_url_encoded: PASSED\n");
}

static void test_query_params_empty(void) {
  query_params_t* params = query_params_parse("");
  assert(params != NULL);
  assert(query_params_get(params, "nonexistent") == NULL);
  query_params_destroy(params);
  printf("test_query_params_empty: PASSED\n");
}

int main(void) {
  test_query_params_parse_simple();
  test_query_params_parse_url_encoded();
  test_query_params_empty();
  printf("All query tests passed!\n");
  return 0;
}
