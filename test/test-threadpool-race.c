/* Copyright libuv contributors. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "uv.h"
#include "task.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int work_counter = 0;
static int complete_counter = 0;
static uv_mutex_t counter_mutex;

static void work_cb(uv_work_t* req) {
  /* Simulate minimal work */
  (void) req;
  uv_mutex_lock(&counter_mutex);
  work_counter++;
  uv_mutex_unlock(&counter_mutex);
  
  /* Small delay to increase chance of race condition */
  uv_sleep(1);
}

static void after_work_cb(uv_work_t* req, int status) {
  ASSERT(status == 0);
  
  uv_mutex_lock(&counter_mutex);
  complete_counter++;
  uv_mutex_unlock(&counter_mutex);
  
  free(req);
}

TEST_IMPL(threadpool_race) {
  uv_work_t* req;
  int i;
  const int num_requests = 1000;
  
  ASSERT(0 == uv_mutex_init(&counter_mutex));
  
  /* Queue many work requests rapidly to stress test the active request counter */
  for (i = 0; i < num_requests; i++) {
    req = malloc(sizeof(*req));
    ASSERT(req != NULL);
    
    ASSERT(0 == uv_queue_work(uv_default_loop(), req, work_cb, after_work_cb));
  }
  
  /* Run event loop until all work is done */
  ASSERT(0 == uv_run(uv_default_loop(), UV_RUN_DEFAULT));
  
  /* Verify all work was completed */
  uv_mutex_lock(&counter_mutex);
  ASSERT(work_counter == num_requests);
  ASSERT(complete_counter == num_requests);
  uv_mutex_unlock(&counter_mutex);
  
  uv_mutex_destroy(&counter_mutex);
  
  MAKE_VALGRIND_HAPPY();
  return 0;
}