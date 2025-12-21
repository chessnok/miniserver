/**
 * @file httpserver.h
 * @brief Main convenience header for the HTTP Server library
 *
 * This header includes all public API headers for easy access.
 * Include this single header to use the HTTP Server library.
 */

#ifndef HTTPSERVER_HTTPSERVER_H
#define HTTPSERVER_HTTPSERVER_H

// Core server API
#include "server.h"

// Request and response handling
#include "request.h"
#include "response.h"

// Router for route management
#include "router.h"

// HTTP components
#include "cookie.h"
#include "headers.h"
#include "query.h"

// JSON utilities
#include "json_util.h"

// Low-level HTTP parsing
#include "http_parser.h"

#endif  // HTTPSERVER_HTTPSERVER_H
