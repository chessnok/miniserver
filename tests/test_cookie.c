/**
 * @file test_cookie.c
 * @brief Tests for cookie parsing and management
 */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <httpserver/cookie.h>

static void test_cookies_parse_simple(void) {
  cookies_t* cookies = cookies_parse("session=abc123; user=john");
  assert(cookies != NULL);

  const char* session = cookies_get(cookies, "session");
  assert(session != NULL);
  assert(strcmp(session, "abc123") == 0);

  const char* user = cookies_get(cookies, "user");
  assert(user != NULL);
  assert(strcmp(user, "john") == 0);

  cookies_destroy(cookies);
  printf("test_cookies_parse_simple: PASSED\n");
}

static void test_cookies_set(void) {
  cookies_t* cookies = cookies_create();
  assert(cookies != NULL);

  assert(cookies_set(cookies, "test", "value") == 0);
  const char* val = cookies_get(cookies, "test");
  assert(val != NULL);
  assert(strcmp(val, "value") == 0);

  cookies_destroy(cookies);
  printf("test_cookies_set: PASSED\n");
}

static void test_cookie_build_set_cookie(void) {
  char* set_cookie = cookie_build_set_cookie("session", "abc123", NULL);
  assert(set_cookie != NULL);
  assert(strstr(set_cookie, "session=abc123") != NULL);
  free(set_cookie);

  cookie_attrs_t attrs = {0};
  attrs.path = "/";
  attrs.max_age = 3600;
  attrs.http_only = 1;

  set_cookie = cookie_build_set_cookie("session", "abc123", &attrs);
  assert(set_cookie != NULL);
  assert(strstr(set_cookie, "Path=/") != NULL);
  assert(strstr(set_cookie, "Max-Age=3600") != NULL);
  assert(strstr(set_cookie, "HttpOnly") != NULL);
  free(set_cookie);

  printf("test_cookie_build_set_cookie: PASSED\n");
}

int main(void) {
  test_cookies_parse_simple();
  test_cookies_set();
  test_cookie_build_set_cookie();
  printf("All cookie tests passed!\n");
  return 0;
}
