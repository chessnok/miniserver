/**
 * @file query.h
 * @brief Query parameter parsing
 */

#ifndef HTTPSERVER_QUERY_H
#define HTTPSERVER_QUERY_H

/**
 * @brief Query parameter entry
 */
typedef struct query_param {
  char* key;
  char* value;
  struct query_param* next;
} query_param_t;

/**
 * @brief Query parameters collection
 */
typedef struct {
  query_param_t* head;
} query_params_t;

/**
 * @brief Create a new query parameters collection
 * @return New query parameters collection, or NULL on failure
 */
query_params_t* query_params_create(void);

/**
 * @brief Parse query string and populate query_params_t
 * @param query_string Query string (e.g., "key1=value1&key2=value2")
 * @return Query parameters collection, or NULL on failure
 */
query_params_t* query_params_parse(const char* query_string);

/**
 * @brief Get a query parameter value by key
 * @param params Query parameters collection
 * @param key Parameter key
 * @return Parameter value, or NULL if not found
 */
const char* query_params_get(const query_params_t* params, const char* key);

/**
 * @brief Add a query parameter
 * @param params Query parameters collection
 * @param key Parameter key
 * @param value Parameter value
 * @return 0 on success, -1 on failure
 */
int query_params_set(query_params_t* params, const char* key,
                     const char* value);

/**
 * @brief Destroy query parameters collection and free memory
 * @param params Query parameters collection to destroy
 */
void query_params_destroy(query_params_t* params);

#endif  // HTTPSERVER_QUERY_H
