/**
 * @file worker_pool.h
 * @brief Worker thread pool for parallel request processing
 */

#ifndef HTTPSERVER_WORKER_POOL_H
#define HTTPSERVER_WORKER_POOL_H

#include "router.h"

/**
 * @brief Worker pool structure (opaque)
 */
typedef struct worker_pool worker_pool_t;

/**
 * @brief Create a new worker pool
 * @param num_workers Number of worker threads to create
 * @return New worker pool, or NULL on failure
 */
worker_pool_t* worker_pool_create(int num_workers);

/**
 * @brief Submit a task to the worker pool
 * @param pool Worker pool instance
 * @param client_fd Client file descriptor
 * @param router Router instance for request handling
 * @return 0 on success, -1 on failure
 */
int worker_pool_submit(worker_pool_t* pool, int client_fd, router_t* router);

/**
 * @brief Destroy worker pool and free resources
 * @param pool Worker pool to destroy
 */
void worker_pool_destroy(worker_pool_t* pool);

/**
 * @brief Get the number of active workers
 * @param pool Worker pool instance
 * @return Number of worker threads
 */
int worker_pool_get_size(const worker_pool_t* pool);

#endif  // HTTPSERVER_WORKER_POOL_H
