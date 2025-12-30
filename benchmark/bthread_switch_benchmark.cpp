// Benchmark for bthread context switch latency
// Measures the time taken for bthread context switches

#include <bthread/bthread.h>
#include <butil/time.h>
#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>
#include <cmath>

// Number of iterations for warm-up
static const int WARMUP_ITERATIONS = 1000;

// Number of iterations for actual benchmark
static const int BENCHMARK_ITERATIONS = 100000;

// Global variables for ping-pong test
static bthread_mutex_t g_mutex;
static bthread_cond_t g_cond;
static volatile bool g_turn = false;  // false = thread1's turn, true = thread2's turn
static volatile bool g_running = true;
static volatile int64_t g_switch_count = 0;

// ============================================================================
// Benchmark 1: bthread_yield latency
// ============================================================================
void benchmark_yield() {
    std::cout << "\n=== Benchmark 1: bthread_yield() latency ===" << std::endl;
    
    // Warm up
    for (int i = 0; i < WARMUP_ITERATIONS; ++i) {
        bthread_yield();
    }
    
    // Measure
    int64_t start = butil::cpuwide_time_ns();
    for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
        bthread_yield();
    }
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / BENCHMARK_ITERATIONS;
    
    std::cout << "  Iterations: " << BENCHMARK_ITERATIONS << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average yield latency: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (BENCHMARK_ITERATIONS * 1e9 / total_ns) << " yields/sec" << std::endl;
}

// ============================================================================
// Benchmark 2: Ping-pong context switch between two bthreads
// ============================================================================
static void* ping_thread(void* arg) {
    int iterations = *static_cast<int*>(arg);
    
    bthread_mutex_lock(&g_mutex);
    for (int i = 0; i < iterations; ++i) {
        while (g_turn != false && g_running) {
            bthread_cond_wait(&g_cond, &g_mutex);
        }
        if (!g_running) break;
        g_turn = true;
        g_switch_count++;
        bthread_cond_signal(&g_cond);
    }
    bthread_mutex_unlock(&g_mutex);
    
    return nullptr;
}

static void* pong_thread(void* arg) {
    int iterations = *static_cast<int*>(arg);
    
    bthread_mutex_lock(&g_mutex);
    for (int i = 0; i < iterations; ++i) {
        while (g_turn != true && g_running) {
            bthread_cond_wait(&g_cond, &g_mutex);
        }
        if (!g_running) break;
        g_turn = false;
        g_switch_count++;
        bthread_cond_signal(&g_cond);
    }
    bthread_mutex_unlock(&g_mutex);
    
    return nullptr;
}

void benchmark_pingpong() {
    std::cout << "\n=== Benchmark 2: Ping-pong context switch ===" << std::endl;
    
    bthread_mutex_init(&g_mutex, nullptr);
    bthread_cond_init(&g_cond, nullptr);
    
    int iterations = BENCHMARK_ITERATIONS / 2;  // Each thread does half
    g_turn = false;
    g_running = true;
    g_switch_count = 0;
    
    bthread_t tid1, tid2;
    
    int64_t start = butil::cpuwide_time_ns();
    
    bthread_start_background(&tid1, nullptr, ping_thread, &iterations);
    bthread_start_background(&tid2, nullptr, pong_thread, &iterations);
    
    bthread_join(tid1, nullptr);
    bthread_join(tid2, nullptr);
    
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / g_switch_count;
    
    std::cout << "  Context switches: " << g_switch_count << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average switch latency: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (g_switch_count * 1e9 / total_ns) << " switches/sec" << std::endl;
    
    bthread_mutex_destroy(&g_mutex);
    bthread_cond_destroy(&g_cond);
}

// ============================================================================
// Benchmark 3: Chain of bthreads (measures task scheduling overhead)
// ============================================================================
struct ChainArg {
    int depth;
    int64_t start_time;
    int64_t* latencies;
};

static void* chain_thread(void* arg) {
    ChainArg* chain_arg = static_cast<ChainArg*>(arg);
    int depth = chain_arg->depth;
    
    if (depth > 0) {
        ChainArg next_arg;
        next_arg.depth = depth - 1;
        next_arg.start_time = butil::cpuwide_time_ns();
        next_arg.latencies = chain_arg->latencies;
        
        bthread_t tid;
        bthread_start_background(&tid, nullptr, chain_thread, &next_arg);
        bthread_join(tid, nullptr);
        
        chain_arg->latencies[depth - 1] = butil::cpuwide_time_ns() - next_arg.start_time;
    }
    
    return nullptr;
}

void benchmark_chain() {
    std::cout << "\n=== Benchmark 3: Bthread chain (scheduling overhead) ===" << std::endl;
    
    const int CHAIN_DEPTH = 1000;
    const int RUNS = 10;
    
    std::vector<double> run_times;
    
    for (int run = 0; run < RUNS; ++run) {
        std::vector<int64_t> latencies(CHAIN_DEPTH);
        
        ChainArg arg;
        arg.depth = CHAIN_DEPTH;
        arg.start_time = butil::cpuwide_time_ns();
        arg.latencies = latencies.data();
        
        int64_t start = butil::cpuwide_time_ns();
        
        bthread_t tid;
        bthread_start_background(&tid, nullptr, chain_thread, &arg);
        bthread_join(tid, nullptr);
        
        int64_t end = butil::cpuwide_time_ns();
        run_times.push_back(static_cast<double>(end - start));
    }
    
    double avg_time = std::accumulate(run_times.begin(), run_times.end(), 0.0) / RUNS;
    double avg_per_thread = avg_time / CHAIN_DEPTH;
    
    std::cout << "  Chain depth: " << CHAIN_DEPTH << std::endl;
    std::cout << "  Runs: " << RUNS << std::endl;
    std::cout << "  Average total time: " << avg_time / 1e6 << " ms" << std::endl;
    std::cout << "  Average per-thread overhead: " << avg_per_thread << " ns" << std::endl;
}

// ============================================================================
// Benchmark 4: Parallel bthreads switching
// ============================================================================
static volatile int64_t g_parallel_switches = 0;
static bthread_mutex_t g_parallel_mutex;

static void* parallel_switch_thread(void* arg) {
    int iterations = *static_cast<int*>(arg);
    int local_count = 0;
    
    for (int i = 0; i < iterations; ++i) {
        bthread_yield();
        local_count++;
    }
    
    bthread_mutex_lock(&g_parallel_mutex);
    g_parallel_switches += local_count;
    bthread_mutex_unlock(&g_parallel_mutex);
    
    return nullptr;
}

void benchmark_parallel_switch() {
    std::cout << "\n=== Benchmark 4: Parallel bthreads yield ===" << std::endl;
    
    const int NUM_THREADS = 8;
    const int ITERATIONS_PER_THREAD = BENCHMARK_ITERATIONS / NUM_THREADS;
    
    bthread_mutex_init(&g_parallel_mutex, nullptr);
    g_parallel_switches = 0;
    
    std::vector<bthread_t> tids(NUM_THREADS);
    int iterations = ITERATIONS_PER_THREAD;
    
    int64_t start = butil::cpuwide_time_ns();
    
    for (int i = 0; i < NUM_THREADS; ++i) {
        bthread_start_background(&tids[i], nullptr, parallel_switch_thread, &iterations);
    }
    
    for (int i = 0; i < NUM_THREADS; ++i) {
        bthread_join(tids[i], nullptr);
    }
    
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / g_parallel_switches;
    
    std::cout << "  Threads: " << NUM_THREADS << std::endl;
    std::cout << "  Total yields: " << g_parallel_switches << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average yield latency: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (g_parallel_switches * 1e9 / total_ns) << " yields/sec" << std::endl;
    
    bthread_mutex_destroy(&g_parallel_mutex);
}

// ============================================================================
// Benchmark 5: Direct context switch measurement using butex
// ============================================================================
static void* wakeup_thread(void* arg) {
    bthread_t* target = static_cast<bthread_t*>(arg);
    for (int i = 0; i < 1000; ++i) {
        bthread_usleep(1);  // Tiny sleep to let other thread run
    }
    return nullptr;
}

void benchmark_usleep() {
    std::cout << "\n=== Benchmark 5: bthread_usleep(1) latency ===" << std::endl;
    
    const int ITERATIONS = 10000;
    
    // Warm up
    for (int i = 0; i < 100; ++i) {
        bthread_usleep(1);
    }
    
    int64_t start = butil::cpuwide_time_ns();
    
    for (int i = 0; i < ITERATIONS; ++i) {
        bthread_usleep(1);
    }
    
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / ITERATIONS;
    
    std::cout << "  Iterations: " << ITERATIONS << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average usleep(1) latency: " << avg_ns << " ns (" << avg_ns / 1000.0 << " us)" << std::endl;
}

// ============================================================================
// Main
// ============================================================================
int main(int argc, char* argv[]) {
    std::cout << "============================================" << std::endl;
    std::cout << "   Bthread Context Switch Benchmark" << std::endl;
    std::cout << "============================================" << std::endl;
    
    // Print system info
    std::cout << "\nSystem info:" << std::endl;
    std::cout << "  CPU cores: " << sysconf(_SC_NPROCESSORS_ONLN) << std::endl;
    
    // Run benchmarks
    benchmark_yield();
    benchmark_pingpong();
    benchmark_chain();
    benchmark_parallel_switch();
    benchmark_usleep();
    
    std::cout << "\n============================================" << std::endl;
    std::cout << "   Benchmark Complete" << std::endl;
    std::cout << "============================================" << std::endl;
    
    return 0;
}
