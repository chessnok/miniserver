/**
 * @file utils.h
 * @brief Utility functions for string manipulation and common helpers
 */

#ifndef HTTPSERVER_UTILS_H
#define HTTPSERVER_UTILS_H

#include <stddef.h>

/**
 * @brief Duplicate a string
 * @param str String to duplicate
 * @return Newly allocated string, or NULL on failure
 */
char* string_dup(const char* str);

/**
 * @brief Trim whitespace from the beginning and end of a string
 * @param str String to trim (modified in place)
 * @return Pointer to the trimmed string
 */
char* string_trim(char* str);

/**
 * @brief Convert string to lowercase
 * @param str String to convert (modified in place)
 * @return Pointer to the converted string
 */
char* string_tolower(char* str);

/**
 * @brief Check if a string starts with a prefix
 * @param str String to check
 * @param prefix Prefix to look for
 * @return 1 if str starts with prefix, 0 otherwise
 */
int string_starts_with(const char* str, const char* prefix);

/**
 * @brief Find the first occurrence of a character in a string
 * @param str String to search
 * @param c Character to find
 * @return Pointer to the character, or NULL if not found
 */
char* string_find_char(const char* str, char c);

/**
 * @brief Split a string by a delimiter
 * @param str String to split
 * @param delim Delimiter character
 * @param count Output parameter for number of tokens
 * @return Array of token strings (caller must free)
 */
char** string_split(const char* str, char delim, int* count);

/**
 * @brief Free a string array created by string_split
 * @param tokens Array of strings to free
 * @param count Number of strings in the array
 */
void string_split_free(char** tokens, int count);

#endif  // HTTPSERVER_UTILS_H
// Test dependency tracking
