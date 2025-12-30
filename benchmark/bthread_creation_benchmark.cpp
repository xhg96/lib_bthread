// Benchmark for bthread creation overhead
// Measures the time taken to create and join bthreads

#include <bthread/bthread.h>
#include <butil/time.h>
#include <iostream>
#include <vector>
#include <numeric>
#include <algorithm>

static const int WARMUP_ITERATIONS = 1000;
static const int BENCHMARK_ITERATIONS = 100000;

// Empty function for minimal overhead measurement
static void* empty_thread(void* arg) {
    return nullptr;
}

// Simple increment function
static void* increment_thread(void* arg) {
    int* counter = static_cast<int*>(arg);
    __sync_fetch_and_add(counter, 1);
    return nullptr;
}

// ============================================================================
// Benchmark 1: Sequential create + join
// ============================================================================
void benchmark_sequential_create_join() {
    std::cout << "\n=== Benchmark 1: Sequential create + join ===" << std::endl;
    
    // Warm up
    for (int i = 0; i < WARMUP_ITERATIONS; ++i) {
        bthread_t tid;
        bthread_start_background(&tid, nullptr, empty_thread, nullptr);
        bthread_join(tid, nullptr);
    }
    
    // Measure
    int64_t start = butil::cpuwide_time_ns();
    for (int i = 0; i < BENCHMARK_ITERATIONS; ++i) {
        bthread_t tid;
        bthread_start_background(&tid, nullptr, empty_thread, nullptr);
        bthread_join(tid, nullptr);
    }
    int64_t end = butil::cpuwide_time_ns();
    
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / BENCHMARK_ITERATIONS;
    
    std::cout << "  Iterations: " << BENCHMARK_ITERATIONS << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average create+join latency: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (BENCHMARK_ITERATIONS * 1e9 / total_ns) << " ops/sec" << std::endl;
}

// ============================================================================
// Benchmark 2: Batch create then batch join
// ============================================================================
void benchmark_batch_create_join() {
    std::cout << "\n=== Benchmark 2: Batch create then batch join ===" << std::endl;
    
    const int BATCH_SIZE = 10000;
    const int BATCHES = 10;
    
    std::vector<bthread_t> tids(BATCH_SIZE);
    
    // Warm up
    for (int i = 0; i < BATCH_SIZE; ++i) {
        bthread_start_background(&tids[i], nullptr, empty_thread, nullptr);
    }
    for (int i = 0; i < BATCH_SIZE; ++i) {
        bthread_join(tids[i], nullptr);
    }
    
    // Measure
    int64_t total_create = 0;
    int64_t total_join = 0;
    
    for (int b = 0; b < BATCHES; ++b) {
        int64_t start_create = butil::cpuwide_time_ns();
        for (int i = 0; i < BATCH_SIZE; ++i) {
            bthread_start_background(&tids[i], nullptr, empty_thread, nullptr);
        }
        int64_t end_create = butil::cpuwide_time_ns();
        
        int64_t start_join = butil::cpuwide_time_ns();
        for (int i = 0; i < BATCH_SIZE; ++i) {
            bthread_join(tids[i], nullptr);
        }
        int64_t end_join = butil::cpuwide_time_ns();
        
        total_create += (end_create - start_create);
        total_join += (end_join - start_join);
    }
    
    int total_ops = BATCH_SIZE * BATCHES;
    double avg_create_ns = static_cast<double>(total_create) / total_ops;
    double avg_join_ns = static_cast<double>(total_join) / total_ops;
    
    std::cout << "  Batch size: " << BATCH_SIZE << std::endl;
    std::cout << "  Batches: " << BATCHES << std::endl;
    std::cout << "  Total operations: " << total_ops << std::endl;
    std::cout << "  Average create latency: " << avg_create_ns << " ns" << std::endl;
    std::cout << "  Average join latency: " << avg_join_ns << " ns" << std::endl;
    std::cout << "  Create throughput: " << (total_ops * 1e9 / total_create) << " creates/sec" << std::endl;
}

// ============================================================================
// Benchmark 3: start_urgent vs start_background
// ============================================================================
void benchmark_urgent_vs_background() {
    std::cout << "\n=== Benchmark 3: start_urgent vs start_background ===" << std::endl;
    
    const int ITERATIONS = 50000;
    
    // Benchmark start_background
    int64_t start_bg = butil::cpuwide_time_ns();
    for (int i = 0; i < ITERATIONS; ++i) {
        bthread_t tid;
        bthread_start_background(&tid, nullptr, empty_thread, nullptr);
        bthread_join(tid, nullptr);
    }
    int64_t end_bg = butil::cpuwide_time_ns();
    
    // Benchmark start_urgent
    int64_t start_urgent = butil::cpuwide_time_ns();
    for (int i = 0; i < ITERATIONS; ++i) {
        bthread_t tid;
        bthread_start_urgent(&tid, nullptr, empty_thread, nullptr);
        bthread_join(tid, nullptr);
    }
    int64_t end_urgent = butil::cpuwide_time_ns();
    
    double avg_bg = static_cast<double>(end_bg - start_bg) / ITERATIONS;
    double avg_urgent = static_cast<double>(end_urgent - start_urgent) / ITERATIONS;
    
    std::cout << "  Iterations: " << ITERATIONS << std::endl;
    std::cout << "  start_background avg: " << avg_bg << " ns" << std::endl;
    std::cout << "  start_urgent avg: " << avg_urgent << " ns" << std::endl;
    std::cout << "  Difference: " << (avg_urgent - avg_bg) << " ns" << std::endl;
}

// ============================================================================
// Benchmark 4: Creation with different stack sizes
// ============================================================================
void benchmark_stack_sizes() {
    std::cout << "\n=== Benchmark 4: Different stack sizes ===" << std::endl;
    
    const int ITERATIONS = 10000;
    
    // Test different stack size attributes
    struct {
        const char* name;
        int stack_type;
    } stack_types[] = {
        {"SMALL (32KB)", BTHREAD_STACKTYPE_SMALL},
        {"NORMAL (1MB)", BTHREAD_STACKTYPE_NORMAL},
        {"LARGE (8MB)", BTHREAD_STACKTYPE_LARGE},
    };
    
    for (const auto& st : stack_types) {
        bthread_attr_t attr = BTHREAD_ATTR_NORMAL;
        attr.stack_type = st.stack_type;
        
        int64_t start = butil::cpuwide_time_ns();
        for (int i = 0; i < ITERATIONS; ++i) {
            bthread_t tid;
            bthread_start_background(&tid, &attr, empty_thread, nullptr);
            bthread_join(tid, nullptr);
        }
        int64_t end = butil::cpuwide_time_ns();
        
        double avg_ns = static_cast<double>(end - start) / ITERATIONS;
        std::cout << "  " << st.name << ": " << avg_ns << " ns/op" << std::endl;
    }
}

// ============================================================================
// Benchmark 5: Concurrent creation from multiple threads
// ============================================================================
static void* creator_thread(void* arg) {
    int iterations = *static_cast<int*>(arg);
    
    for (int i = 0; i < iterations; ++i) {
        bthread_t tid;
        bthread_start_background(&tid, nullptr, empty_thread, nullptr);
        bthread_join(tid, nullptr);
    }
    
    return nullptr;
}

void benchmark_concurrent_creation() {
    std::cout << "\n=== Benchmark 5: Concurrent creation ===" << std::endl;
    
    const int NUM_CREATORS = 4;
    const int ITERATIONS_PER_CREATOR = 10000;
    
    std::vector<bthread_t> creators(NUM_CREATORS);
    int iterations = ITERATIONS_PER_CREATOR;
    
    int64_t start = butil::cpuwide_time_ns();
    
    for (int i = 0; i < NUM_CREATORS; ++i) {
        bthread_start_background(&creators[i], nullptr, creator_thread, &iterations);
    }
    
    for (int i = 0; i < NUM_CREATORS; ++i) {
        bthread_join(creators[i], nullptr);
    }
    
    int64_t end = butil::cpuwide_time_ns();
    
    int total_ops = NUM_CREATORS * ITERATIONS_PER_CREATOR;
    double total_ns = static_cast<double>(end - start);
    double avg_ns = total_ns / total_ops;
    
    std::cout << "  Creator threads: " << NUM_CREATORS << std::endl;
    std::cout << "  Total creations: " << total_ops << std::endl;
    std::cout << "  Total time: " << total_ns / 1e6 << " ms" << std::endl;
    std::cout << "  Average latency: " << avg_ns << " ns" << std::endl;
    std::cout << "  Throughput: " << (total_ops * 1e9 / total_ns) << " creates/sec" << std::endl;
}

// ============================================================================
// Main
// ============================================================================
int main(int argc, char* argv[]) {
    std::cout << "============================================" << std::endl;
    std::cout << "   Bthread Creation Benchmark" << std::endl;
    std::cout << "============================================" << std::endl;
    
    std::cout << "\nSystem info:" << std::endl;
    std::cout << "  CPU cores: " << sysconf(_SC_NPROCESSORS_ONLN) << std::endl;
    
    benchmark_sequential_create_join();
    benchmark_batch_create_join();
    benchmark_urgent_vs_background();
    benchmark_stack_sizes();
    benchmark_concurrent_creation();
    
    std::cout << "\n============================================" << std::endl;
    std::cout << "   Benchmark Complete" << std::endl;
    std::cout << "============================================" << std::endl;
    
    return 0;
}
