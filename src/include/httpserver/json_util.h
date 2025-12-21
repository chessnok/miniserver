/**
 * @file json_util.h
 * @brief JSON serialization/deserialization utilities (cJSON wrapper)
 */

#ifndef HTTPSERVER_JSON_UTIL_H
#define HTTPSERVER_JSON_UTIL_H

#include <cjson/cJSON.h>

/**
 * @brief Parse JSON string into cJSON object
 * @param json_string JSON string to parse
 * @return cJSON object, or NULL on error (caller must free with cJSON_Delete)
 */
cJSON* json_parse(const char* json_string);

/**
 * @brief Serialize cJSON object to string
 * @param json cJSON object to serialize
 * @return JSON string, or NULL on error (caller must free)
 */
char* json_stringify(const cJSON* json);

/**
 * @brief Get string value from JSON object by key
 * @param json JSON object
 * @param key Key to look up
 * @return String value, or NULL if not found
 */
const char* json_get_string(const cJSON* json, const char* key);

/**
 * @brief Get integer value from JSON object by key
 * @param json JSON object
 * @param key Key to look up
 * @param default_value Default value if key not found
 * @return Integer value
 */
int json_get_int(const cJSON* json, const char* key, int default_value);

/**
 * @brief Get double value from JSON object by key
 * @param json JSON object
 * @param key Key to look up
 * @param default_value Default value if key not found
 * @return Double value
 */
double json_get_double(const cJSON* json, const char* key,
                       double default_value);

/**
 * @brief Get boolean value from JSON object by key
 * @param json JSON object
 * @param key Key to look up
 * @param default_value Default value if key not found
 * @return Boolean value (0 or 1)
 */
int json_get_bool(const cJSON* json, const char* key, int default_value);

/**
 * @brief Create a new JSON object
 * @return New JSON object, or NULL on error
 */
cJSON* json_create_object(void);

/**
 * @brief Add string to JSON object
 * @param json JSON object
 * @param key Key name
 * @param value String value
 * @return 0 on success, -1 on error
 */
int json_add_string(cJSON* json, const char* key, const char* value);

/**
 * @brief Add integer to JSON object
 * @param json JSON object
 * @param key Key name
 * @param value Integer value
 * @return 0 on success, -1 on error
 */
int json_add_int(cJSON* json, const char* key, int value);

/**
 * @brief Add double to JSON object
 * @param json JSON object
 * @param key Key name
 * @param value Double value
 * @return 0 on success, -1 on error
 */
int json_add_double(cJSON* json, const char* key, double value);

/**
 * @brief Add boolean to JSON object
 * @param json JSON object
 * @param key Key name
 * @param value Boolean value
 * @return 0 on success, -1 on error
 */
int json_add_bool(cJSON* json, const char* key, int value);

#endif  // HTTPSERVER_JSON_UTIL_H
