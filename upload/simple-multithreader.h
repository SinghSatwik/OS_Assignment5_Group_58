#include <iostream>
#include <list>
#include <functional>
#include <stdlib.h>
#include <cstring>
#include <stdio.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>
#include <chrono>

int user_main(int argc, char **argv);

/* Demonstration on how to pass lambda as parameter.
 * "&&" means r-value reference. You may read about it online.
 */
void demonstration(std::function<void()> && lambda) {
  lambda();
}

int main(int argc, char **argv) {
  /* 
   * Declaration of a sample C++ lambda function
   * that captures variable 'x' by value and 'y'
   * by reference. Global variables are by default
   * captured by reference and are not to be supplied
   * in the capture list. Only local variables must be 
   * explicity captured if they are used inside lambda.
   */
  int x=5,y=1;
  // Declaring a lambda expression that accepts void type parameter
  auto /*name*/ lambda1 = /*capture list*/[/*by value*/ x, /*by reference*/ &y](void) {
    /* Any changes to 'x' will throw compilation error as x is captured by value */
    y = 5;
    std::cout<<"====== Welcome to Assignment-"<<y<<" of the CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  // Executing the lambda function
  demonstration(lambda1); // the value of x is still 5, but the value of y is now 5

  int rc = user_main(argc, argv);
 
  auto /*name*/ lambda2 = [/*nothing captured*/]() {
    std::cout<<"====== Hope you enjoyed CSE231(A) ======\n";
    /* you can have any number of statements inside this lambda body */
  };
  demonstration(lambda2);
  return rc;
}

#define main user_main

typedef std::function<void(int, int)> chunkfunc_t;

//stores the range and function assigned to each thread
typedef struct {
  int low;               
  int high;                 
  const chunkfunc_t *body;  
} threadargs_t;

static void smErrorReport(const char *where, int err) {
  fprintf(stderr, "SimpleMultithreader error in %s: %s\n", where, strerror(err));
  exit(EXIT_FAILURE);
}

//return the current time in millisec
static double current_time_ms() {
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) smErrorReport("clock_gettime", errno);
  return ts.tv_sec * 1000.0 + ts.tv_nsec / 1.0e6;
}

//execute the assigned work for a thread
static void *thread_worker(void *ptr) {
  threadargs_t *args = (threadargs_t *)ptr;
  (*args->body)(args->low, args->high);
  return NULL;
}

static bool sm_isvalid(int low, int high, int numThreads, const char *api) {
  if (numThreads < 1) {
    fprintf(stderr, "SimpleMultithreader error in %s: numThreads must be >= 1 (got %d)\n", api, numThreads);
    exit(EXIT_FAILURE);
  }
  return low < high;
}

static void run_parallel(int low, int high, int numThreads, const chunkfunc_t &body, const char *api) {
  double t_start = current_time_ms();
  int total = high - low;
  int nthreads = numThreads;

  //work div among diff thread
  int chunk_size = total / nthreads;   
  int remainder = total % nthreads;  

  pthread_t *tids = new pthread_t[nthreads];
  threadargs_t *args = new threadargs_t[nthreads];

  int current_start = low;

  for (int t = 0; t < nthreads; t++) {
    int len = chunk_size + (t < remainder ? 1 : 0);
    args[t].low = current_start;
    args[t].high = current_start + len;
    args[t].body = &body;
    current_start += len;
  }

  //create thread to execute their assigned ranges
  for (int t = 1; t < nthreads; t++) {
    int rc = pthread_create(&tids[t], NULL, thread_worker, &args[t]);
    if (rc != 0) smErrorReport("pthread_create", rc);
  }

  body(args[0].low, args[0].high);

  //main thread to wait until all return
  for (int t = 1; t < nthreads; t++) {
    int rc = pthread_join(tids[t], NULL);
    if (rc != 0) smErrorReport("pthread_join", rc);
  }

  delete[] tids;
  delete[] args;

  double t_end = current_time_ms();
  printf("[SimpleMultithreader] %s with %d thread(s) took %.3f ms\n",
         api, numThreads, t_end - t_start);
}


void parallel_for(int low, int high, std::function<void(int)> &&lambda, int numThreads) {
  if (!sm_isvalid(low, high, numThreads, "parallel_for(1D)")) {
    printf("[SimpleMultithreader] parallel_for(1D) with %d thread(s) took 0.000 ms (empty range)\n",numThreads);
    return;
  }
  chunkfunc_t body = [&lambda](int low, int high) {
    for (int i = low; i < high; i++) lambda(i);
  };
  run_parallel(low, high, numThreads, body, "parallel_for(1D)");
}

void parallel_for(int low1, int high1, int low2, int high2,
                  std::function<void(int, int)> &&lambda, int numThreads) {
  if (!sm_isvalid(low1, high1, numThreads, "parallel_for(2D)") || low2 >= high2) {
    printf("[SimpleMultithreader] parallel_for(2D) with %d thread(s) took 0.000 ms (empty range)\n",numThreads);
    return;
  }
  chunkfunc_t body = [&lambda, low2, high2](int low, int high) {
    for (int i = low; i < high; i++)
      for (int j = low2; j < high2; j++) lambda(i, j);
  };
  run_parallel(low1, high1, numThreads, body, "parallel_for(2D)");
}

