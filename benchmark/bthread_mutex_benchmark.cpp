// Benchmark for bthread mutex performance
// Compares bthread_mutex with pthread_mutex

#include <bthread/bthread.h>
#include <butil/time.h>
#include <pthread.h>
#include <iostream>
#include <vector>
#include <atomic>

static const int BENCHMARK_ITERATIONS = 1000000;

// ============================================================================
// Benchmark 1: Uncontended mutex lock/unlock
// ============================================================================
void benchmark_uncontended() {
    std::cout << "\n=== Benchmark 1: Uncontended lock/unlock ===" << std::endl;
    
    // bthread_mutex
    {
        bthread_mutex_t mutex;
        bthread_mutex_init(&mutex, nullptr);
        
        int64_t start = butil::cpuwide_time_ns();
        for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
            bthread_mutex_lock(&mutex);
            bthread_mutex_unlock(&mutex);
        }
        int64_t end = butil::cpuwide_time_ns();
        
        double avg_ns = static_cast<double>(end - start) / BENCHMARK_ITERATIONS;
        std::cout << "  bthread_mutex: " << avg_ns << " ns/op" << std::endl;
        
        bthread_mutex_destroy(&mutex);
    }
    
    // pthread_mutex
    {
        pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
        
        int64_t start = butil::cpuwide_time_ns();
        for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
            pthread_mutex_lock(&mutex);
            pthread_mutex_unlock(&mutex);
        }
        int64_t end = butil::cpuwide_time_ns();
        
        double avg_ns = static_cast<double>(end - start) / BENCHMARK_ITERATIONS;
        std::cout << "  pthread_mutex: " << avg_ns << " ns/op" << std::endl;
        
        pthread_mutex_destroy(&mutex);
    }
}

// ============================================================================
// Benchmark 2: Contended mutex (multiple bthreads)
// ============================================================================
struct ContendedArgs {
    bthread_mutex_t* mutex;
    int iterations;
    volatile int64_t* counter;
};

static void* contended_worker(void* arg) {
    ContendedArgs* args = static_cast<ContendedArgs*>(arg);
    
    for (int i = 0; i < args->iterations; ++i) {
        bthread_mutex_lock(args->mutex);
        (*args->counter)++;
        bthread_mutex_unlock(args->mutex);
    }
    
    return nullptr;
}

void benchmark_contended() {
    std::cout << "\n=== Benchmark 2: Contended mutex (bthreads) ===" << std::endl;
    
    const int ITERATIONS = 100000;
    const int thread_counts[] = {2, 4, 8, 16};
    
    for (int num_threads : thread_counts) {
        bthread_mutex_t mutex;
        bthread_mutex_init(&mutex, nullptr);
        volatile int64_t counter = 0;
        
        std::vector<bthread_t> tids(num_threads);
        ContendedArgs args = {&mutex, ITERATIONS / num_threads, &counter};
        
        int64_t start = butil::cpuwide_time_ns();
        
        for (int i = 0; i < num_threads; ++i) {
            bthread_start_background(&tids[i], nullptr, contended_worker, &args);
        }
        
        for (int i = 0; i < num_threads; ++i) {
            bthread_join(tids[i], nullptr);
        }
        
        int64_t end = butil::cpuwide_time_ns();
        
        double total_ops = counter;
        double total_ns = static_cast<double>(end - start);
        double avg_ns = total_ns / total_ops;
        
        std::cout << "  " << num_threads << " threads: " << avg_ns << " ns/op, "
                  << (total_ops * 1e9 / total_ns) << " ops/sec" << std::endl;
        
        bthread_mutex_destroy(&mutex);
    }
}

// ============================================================================
// Benchmark 3: Contended mutex (pthreads for comparison)
// ============================================================================
struct PthreadContendedArgs {
    pthread_mutex_t* mutex;
    int iterations;
    std::atomic<int64_t>* counter;
};

static void* pthread_contended_worker(void* arg) {
    PthreadContendedArgs* args = static_cast<PthreadContendedArgs*>(arg);
    
    for (int i = 0; i < args->iterations; ++i) {
        pthread_mutex_lock(args->mutex);
        args->counter->fetch_add(1, std::memory_order_relaxed);
        pthread_mutex_unlock(args->mutex);
    }
    
    return nullptr;
}

void benchmark_pthread_contended() {
    std::cout << "\n=== Benchmark 3: Contended mutex (pthreads) ===" << std::endl;
    
    const int ITERATIONS = 100000;
    const int thread_counts[] = {2, 4, 8, 16};
    
    for (int num_threads : thread_counts) {
        pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
        std::atomic<int64_t> counter(0);
        
        std::vector<pthread_t> tids(num_threads);
        PthreadContendedArgs args = {&mutex, ITERATIONS / num_threads, &counter};
        
        int64_t start = butil::cpuwide_time_ns();
        
        for (int i = 0; i < num_threads; ++i) {
            pthread_create(&tids[i], nullptr, pthread_contended_worker, &args);
        }
        
        for (int i = 0; i < num_threads; ++i) {
            pthread_join(tids[i], nullptr);
        }
        
        int64_t end = butil::cpuwide_time_ns();
        
        double total_ops = counter.load();
        double total_ns = static_cast<double>(end - start);
        double avg_ns = total_ns / total_ops;
        
        std::cout << "  " << num_threads << " threads: " << avg_ns << " ns/op, "
                  << (total_ops * 1e9 / total_ns) << " ops/sec" << std::endl;
        
        pthread_mutex_destroy(&mutex);
    }
}

// ============================================================================
// Benchmark 4: Trylock performance
// ============================================================================
void benchmark_trylock() {
    std::cout << "\n=== Benchmark 4: Trylock performance ===" << std::endl;
    
    // bthread_mutex_trylock
    {
        bthread_mutex_t mutex;
        bthread_mutex_init(&mutex, nullptr);
        
        int success = 0;
        int64_t start = butil::cpuwide_time_ns();
        for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
            if (bthread_mutex_trylock(&mutex) == 0) {
                success++;
                bthread_mutex_unlock(&mutex);
            }
        }
        int64_t end = butil::cpuwide_time_ns();
        
        double avg_ns = static_cast<double>(end - start) / BENCHMARK_ITERATIONS;
        std::cout << "  bthread_mutex_trylock: " << avg_ns << " ns/op (success: " << success << ")" << std::endl;
        
        bthread_mutex_destroy(&mutex);
    }
    
    // pthread_mutex_trylock
    {
        pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
        
        int success = 0;
        int64_t start = butil::cpuwide_time_ns();
        for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
            if (pthread_mutex_trylock(&mutex) == 0) {
                success++;
                pthread_mutex_unlock(&mutex);
            }
        }
        int64_t end = butil::cpuwide_time_ns();
        
        double avg_ns = static_cast<double>(end - start) / BENCHMARK_ITERATIONS;
        std::cout << "  pthread_mutex_trylock: " << avg_ns << " ns/op (success: " << success << ")" << std::endl;
        
        pthread_mutex_destroy(&mutex);
    }
}

// ============================================================================
// Benchmark 5: Condition variable signal/wait
// ============================================================================
struct CondArgs {
    bthread_mutex_t* mutex;
    bthread_cond_t* cond;
    volatile bool* ready;
    volatile int* counter;
    int iterations;
};

static void* cond_waiter(void* arg) {
    CondArgs* args = static_cast<CondArgs*>(arg);
    
    for (int i = 0; i < args->iterations; ++i) {
        bthread_mutex_lock(args->mutex);
        while (!(*args->ready)) {
            bthread_cond_wait(args->cond, args->mutex);
        }
        *args->ready = false;
        (*args->counter)++;
        bthread_mutex_unlock(args->mutex);
        bthread_cond_signal(args->cond);
    }
    
    return nullptr;
}

static void* cond_signaler(void* arg) {
    CondArgs* args = static_cast<CondArgs*>(arg);
    
    for (int i = 0; i < args->iterations; ++i) {
        bthread_mutex_lock(args->mutex);
        while (*args->ready) {
            bthread_cond_wait(args->cond, args->mutex);
        }
        *args->ready = true;
        (*args->counter)++;
        bthread_mutex_unlock(args->mutex);
        bthread_cond_signal(args->cond);
    }
    
    return nullptr;
}

void benchmark_cond_var() {
    std::cout << "\n=== Benchmark 5: Condition variable ===" << std::endl;
    
    const int ITERATIONS = 50000;
    
    bthread_mutex_t mutex;
    bthread_cond_t cond;
    bthread_mutex_init(&mutex, nullptr);
    bthread_cond_init(&cond, nullptr);
    
    volatile bool ready = false;
    volatile int counter = 0;
    
    CondArgs args = {&mutex, &cond, &ready, &counter, ITERATIONS};
    
    bthread_t waiter, signaler;
    
    int64_t start = butil::cpuwide_time_ns();
    
    bthread_start_background(&waiter, nullptr, cond_waiter, &args);
    bthread_start_background(&signaler, nullptr, cond_signaler, &args);
    
    bthread_join(waiter, nullptr);
    bthread_join(signaler, nullptr);
    
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / counter;
    
    std::cout << "  Operations: " << counter << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average signal+wait: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (counter * 1e9 / total_ns) << " ops/sec" << std::endl;
    
    bthread_mutex_destroy(&mutex);
    bthread_cond_destroy(&cond);
}

// ============================================================================
// Main
// ============================================================================
int main(int argc, char* argv[]) {
    std::cout << "============================================" << std::endl;
    std::cout << "   Bthread Mutex Benchmark" << std::endl;
    std::cout << "============================================" << std::endl;
    
    std::cout << "\nSystem info:" << std::endl;
    std::cout << "  CPU cores: " << sysconf(_SC_NPROCESSORS_ONLN) << std::endl;
    
    benchmark_uncontended();
    benchmark_contended();
    benchmark_pthread_contended();
    benchmark_trylock();
    benchmark_cond_var();
    
    std::cout << "\n============================================" << std::endl;
    std::cout << "   Benchmark Complete" << std::endl;
    std::cout << "============================================" << std::endl;
    
    return 0;
}
