/**
 * @file file_serving_demo.c
 * @brief Example demonstrating zero-copy file serving with sendfile()
 *
 * This example demonstrates:
 * - Serving files using sendfile() for zero-copy transmission
 * - Automatic Content-Type detection
 * - Efficient handling of large files without loading into RAM
 */

#include <httpserver/httpserver.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define WEB_ROOT "web"
#define DEFAULT_FILE "index.html"

/**
 * @brief Create a simple test HTML file if it doesn't exist
 */
static void create_test_files(void) {
  // Create web directory
  mkdir(WEB_ROOT, 0755);

  // Create index.html
  FILE* fp = fopen(WEB_ROOT "/" DEFAULT_FILE, "w");
  if (fp) {
    fprintf(fp, "<!DOCTYPE html>\n");
    fprintf(fp, "<html><head><title>File Serving Demo</title></head>\n");
    fprintf(fp, "<body>\n");
    fprintf(fp, "<h1>File Serving Demo</h1>\n");
    fprintf(fp, "<p>This file is served using zero-copy sendfile().</p>\n");
    fprintf(fp, "<p>The file is transferred directly from kernel page cache to network buffer.</p>\n");
    fprintf(fp, "<p>No double copying to RAM!</p>\n");
    fprintf(fp, "</body></html>\n");
    fclose(fp);
  }

  // Create a test.txt file
  fp = fopen(WEB_ROOT "/test.txt", "w");
  if (fp) {
    fprintf(fp, "This is a test text file.\n");
    fprintf(fp, "It is served using sendfile() for zero-copy transmission.\n");
    fclose(fp);
  }

  // Create a large test file (1MB)
  fp = fopen(WEB_ROOT "/large.bin", "w");
  if (fp) {
    char buffer[1024];
    memset(buffer, 'A', sizeof(buffer));
    for (int i = 0; i < 1024; i++) {
      fwrite(buffer, 1, sizeof(buffer), fp);
    }
    fclose(fp);
    printf("Created large test file: %s/large.bin (1MB)\n", WEB_ROOT);
  }
}

/**
 * @brief Handler for root route - serves index.html
 */
void root_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  char filepath[256];
  snprintf(filepath, sizeof(filepath), "%s/%s", WEB_ROOT, DEFAULT_FILE);

  http_response_set_status(res, 200);
  if (http_response_send_file(res, req->client_fd, filepath) != 0) {
    // File not found or error
    http_response_set_status(res, 404);
    http_response_set_body(res, "File not found");
  }
}

/**
 * @brief Handler for /file/<filename> route
 */
void file_handler(http_request_t* req, http_response_t* res) {
  const char* filename = http_request_get_route_param(req, "filename");
  if (filename == NULL) {
    http_response_set_status(res, 400);
    http_response_set_body(res, "Bad Request: filename parameter required");
    return;
  }

  char filepath[512];
  snprintf(filepath, sizeof(filepath), "%s/%s", WEB_ROOT, filename);

  // Security: prevent directory traversal
  if (strstr(filename, "..") != NULL || strchr(filename, '/') != NULL) {
    http_response_set_status(res, 403);
    http_response_set_body(res, "Forbidden");
    return;
  }

  http_response_set_status(res, 200);
  if (http_response_send_file(res, req->client_fd, filepath) != 0) {
    // File not found or error
    http_response_set_status(res, 404);
    http_response_set_body(res, "File not found");
  }
}

/**
 * @brief Handler for /info route
 */
void info_handler(http_request_t* req, http_response_t* res) {
  (void)req;
  char body[512];
  snprintf(body, sizeof(body),
           "File Serving Information:\n"
           "- Zero-copy transmission: sendfile()\n"
           "- Direct transfer from kernel page cache to network buffer\n"
           "- No double copying to RAM\n"
           "- Automatic Content-Type detection\n"
           "\nAvailable files:\n"
           "  - / (serves index.html)\n"
           "  - /file/test.txt\n"
           "  - /file/large.bin (1MB test file)\n");
  http_response_set_status(res, 200);
  http_response_set_body(res, body);
}

int main(void) {
  printf("Starting HTTP server with file serving on port 8080...\n");
  printf("File Serving features:\n");
  printf("  - Zero-copy file transmission using sendfile()\n");
  printf("  - Direct transfer from kernel page cache\n");
  printf("  - Automatic Content-Type detection\n");
  printf("  - Efficient handling of large files\n");
  printf("\nCreating test files in '%s' directory...\n", WEB_ROOT);
  create_test_files();
  printf("\nTry these URLs:\n");
  printf("  curl http://localhost:8080/\n");
  printf("  curl http://localhost:8080/info\n");
  printf("  curl http://localhost:8080/file/test.txt\n");
  printf("  curl -o /tmp/large.bin http://localhost:8080/file/large.bin\n");
  printf("\nTo test with a browser:\n");
  printf("  Open http://localhost:8080/ in your browser\n");
  printf("\nPress Ctrl+C to stop\n\n");

  // Create server on port 8080
  http_server_t* server = http_server_create(8080);
  if (server == NULL) {
    fprintf(stderr, "Failed to create server\n");
    return EXIT_FAILURE;
  }

  // Register routes
  http_server_register_route(server, "GET", "/", root_handler);
  http_server_register_route(server, "GET", "/info", info_handler);
  http_server_register_route(server, "GET", "/file/<str:filename>", file_handler);

  // Start server (blocks until stopped)
  int result = http_server_start(server);

  // Cleanup
  http_server_destroy(server);

  if (result != 0) {
    fprintf(stderr, "Server error\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}


