/**
 * @file worker_pool.c
 * @brief Implementation of worker thread pool
 */

#include <httpserver/request.h>
#include <httpserver/response.h>
#include <httpserver/router.h>
#include <httpserver/worker_pool.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/**
 * @brief Task structure for worker pool
 */
typedef struct task {
  int client_fd;
  router_t* router;
  struct task* next;
} task_t;

/**
 * @brief Worker pool structure
 */
struct worker_pool {
  int num_workers;
  pthread_t* threads;
  task_t* task_queue_head;
  task_t* task_queue_tail;
  pthread_mutex_t queue_mutex;
  pthread_cond_t queue_cond;
  int shutdown;
};

/**
 * @brief Handle a client request
 * @param client_fd Client file descriptor
 * @param router Router instance
 */
static void handle_client(int client_fd, router_t* router) {
  // Parse request
  http_request_t* req = http_request_parse(client_fd);
  if (req == NULL) {
    close(client_fd);
    return;
  }

  // Store client_fd in request for handlers (e.g., file serving)
  req->client_fd = client_fd;

  // Create response
  http_response_t* res = http_response_create();
  if (res == NULL) {
    http_request_destroy(req);
    close(client_fd);
    return;
  }

  // Dispatch to router
  int matched = router_dispatch(router, req->method, req->path, req, res);

  if (matched != 0) {
    // 404 Not Found
    http_response_set_status(res, 404);
    http_response_set_body(res, "Not Found");
  }

  // Send response if not already sent (e.g., via sendfile)
  if (!res->response_sent) {
    char* response_str = http_response_to_string(res);
    if (response_str != NULL) {
      write(client_fd, response_str, strlen(response_str));
      free(response_str);
    }
  }

  // Cleanup
  http_request_destroy(req);
  http_response_destroy(res);
  close(client_fd);
}

/**
 * @brief Worker thread function
 * @param arg Worker pool instance
 * @return NULL
 */
static void* worker_thread(void* arg) {
  worker_pool_t* pool = (worker_pool_t*)arg;

  while (1) {
    task_t* task = NULL;

    // Lock queue
    pthread_mutex_lock(&pool->queue_mutex);

    // Wait for task or shutdown
    while (pool->task_queue_head == NULL && !pool->shutdown) {
      pthread_cond_wait(&pool->queue_cond, &pool->queue_mutex);
    }

    // Check for shutdown
    if (pool->shutdown && pool->task_queue_head == NULL) {
      pthread_mutex_unlock(&pool->queue_mutex);
      break;
    }

    // Get task from queue
    if (pool->task_queue_head != NULL) {
      task = pool->task_queue_head;
      pool->task_queue_head = task->next;
      if (pool->task_queue_head == NULL) {
        pool->task_queue_tail = NULL;
      }
    }

    pthread_mutex_unlock(&pool->queue_mutex);

    // Process task
    if (task != NULL) {
      handle_client(task->client_fd, task->router);
      free(task);
    }
  }

  return NULL;
}

worker_pool_t* worker_pool_create(int num_workers) {
  if (num_workers <= 0) {
    return NULL;
  }

  worker_pool_t* pool = (worker_pool_t*)malloc(sizeof(worker_pool_t));
  if (pool == NULL) {
    return NULL;
  }

  pool->num_workers = num_workers;
  pool->threads = (pthread_t*)malloc(sizeof(pthread_t) * num_workers);
  if (pool->threads == NULL) {
    free(pool);
    return NULL;
  }

  pool->task_queue_head = NULL;
  pool->task_queue_tail = NULL;
  pool->shutdown = 0;

  if (pthread_mutex_init(&pool->queue_mutex, NULL) != 0) {
    free(pool->threads);
    free(pool);
    return NULL;
  }

  if (pthread_cond_init(&pool->queue_cond, NULL) != 0) {
    pthread_mutex_destroy(&pool->queue_mutex);
    free(pool->threads);
    free(pool);
    return NULL;
  }

  // Create worker threads
  for (int i = 0; i < num_workers; i++) {
    if (pthread_create(&pool->threads[i], NULL, worker_thread, pool) != 0) {
      // Cleanup on failure
      pool->shutdown = 1;
      pthread_cond_broadcast(&pool->queue_cond);
      for (int j = 0; j < i; j++) {
        pthread_join(pool->threads[j], NULL);
      }
      pthread_cond_destroy(&pool->queue_cond);
      pthread_mutex_destroy(&pool->queue_mutex);
      free(pool->threads);
      free(pool);
      return NULL;
    }
  }

  return pool;
}

int worker_pool_submit(worker_pool_t* pool, int client_fd, router_t* router) {
  if (pool == NULL || client_fd < 0 || router == NULL) {
    return -1;
  }

  // Create task
  task_t* task = (task_t*)malloc(sizeof(task_t));
  if (task == NULL) {
    return -1;
  }

  task->client_fd = client_fd;
  task->router = router;
  task->next = NULL;

  // Add to queue
  pthread_mutex_lock(&pool->queue_mutex);

  if (pool->shutdown) {
    pthread_mutex_unlock(&pool->queue_mutex);
    free(task);
    close(client_fd);
    return -1;
  }

  if (pool->task_queue_tail == NULL) {
    pool->task_queue_head = task;
    pool->task_queue_tail = task;
  } else {
    pool->task_queue_tail->next = task;
    pool->task_queue_tail = task;
  }

  pthread_cond_signal(&pool->queue_cond);
  pthread_mutex_unlock(&pool->queue_mutex);

  return 0;
}

void worker_pool_destroy(worker_pool_t* pool) {
  if (pool == NULL) {
    return;
  }

  // Signal shutdown
  pthread_mutex_lock(&pool->queue_mutex);
  pool->shutdown = 1;
  pthread_cond_broadcast(&pool->queue_cond);
  pthread_mutex_unlock(&pool->queue_mutex);

  // Wait for all threads
  for (int i = 0; i < pool->num_workers; i++) {
    pthread_join(pool->threads[i], NULL);
  }

  // Cleanup remaining tasks
  task_t* task = pool->task_queue_head;
  while (task != NULL) {
    task_t* next = task->next;
    close(task->client_fd);
    free(task);
    task = next;
  }

  // Destroy synchronization primitives
  pthread_cond_destroy(&pool->queue_cond);
  pthread_mutex_destroy(&pool->queue_mutex);

  // Free resources
  free(pool->threads);
  free(pool);
}

int worker_pool_get_size(const worker_pool_t* pool) {
  if (pool == NULL) {
    return 0;
  }
  return pool->num_workers;
}
