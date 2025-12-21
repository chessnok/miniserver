/**
 * @file cookie.h
 * @brief Cookie parsing and management
 */

#ifndef HTTPSERVER_COOKIE_H
#define HTTPSERVER_COOKIE_H

/**
 * @brief Cookie entry
 */
typedef struct cookie {
  char* name;
  char* value;
  struct cookie* next;
} cookie_t;

/**
 * @brief Cookies collection
 */
typedef struct {
  cookie_t* head;
} cookies_t;

/**
 * @brief Cookie attributes for Set-Cookie header
 */
typedef struct {
  char* expires;
  char* path;
  char* domain;
  int max_age;
  int secure;
  int http_only;
} cookie_attrs_t;

/**
 * @brief Create a new cookies collection
 * @return New cookies collection, or NULL on failure
 */
cookies_t* cookies_create(void);

/**
 * @brief Parse Cookie header and populate cookies_t
 * @param cookie_header Cookie header value
 * @return Cookies collection, or NULL on failure
 */
cookies_t* cookies_parse(const char* cookie_header);

/**
 * @brief Get a cookie value by name
 * @param cookies Cookies collection
 * @param name Cookie name
 * @return Cookie value, or NULL if not found
 */
const char* cookies_get(const cookies_t* cookies, const char* name);

/**
 * @brief Add a cookie
 * @param cookies Cookies collection
 * @param name Cookie name
 * @param value Cookie value
 * @return 0 on success, -1 on failure
 */
int cookies_set(cookies_t* cookies, const char* name, const char* value);

/**
 * @brief Create a Set-Cookie header string
 * @param name Cookie name
 * @param value Cookie value
 * @param attrs Cookie attributes (can be NULL)
 * @return Set-Cookie header string, or NULL on failure (caller must free)
 */
char* cookie_build_set_cookie(const char* name, const char* value,
                              const cookie_attrs_t* attrs);

/**
 * @brief Destroy cookies collection and free memory
 * @param cookies Cookies collection to destroy
 */
void cookies_destroy(cookies_t* cookies);

#endif  // HTTPSERVER_COOKIE_H
// Test comment
// Another test
// Test comment for dependency tracking
// Test comment for dependency tracking
// Final test
