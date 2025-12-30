// Licensed to the Apache Software Foundation (ASF) under one
// or more contributor license agreements.  See the NOTICE file
// distributed with this work for additional information
// regarding copyright ownership.  The ASF licenses this file
// to you under the Apache License, Version 2.0 (the
// "License"); you may not use this file except in compliance
// with the License.  You may obtain a copy of the License at
//
//   http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing,
// software distributed under the License is distributed on an
// "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
// KIND, either express or implied.  See the License for the
// specific language governing permissions and limitations
// under the License.

// Example: Simple bthread producer-consumer pattern

#include <iostream>
#include <atomic>
#include <vector>
#include "bthread/bthread.h"
#include "bthread/mutex.h"
#include "bthread/condition_variable.h"

// Shared state
static bthread::Mutex g_mutex;
static bthread::ConditionVariable g_cond;
static std::vector<int> g_queue;
static std::atomic<bool> g_done{false};
static const int kNumItems = 100;

void* producer(void* arg) {
    int producer_id = reinterpret_cast<intptr_t>(arg);
    
    for (int i = 0; i < kNumItems; ++i) {
        {
            std::lock_guard<bthread::Mutex> lock(g_mutex);
            g_queue.push_back(producer_id * 1000 + i);
        }
        g_cond.notify_one();
        
        // Yield to allow other bthreads to run
        bthread_yield();
    }
    
    std::cout << "Producer " << producer_id << " finished" << std::endl;
    return nullptr;
}

void* consumer(void* arg) {
    int consumer_id = reinterpret_cast<intptr_t>(arg);
    int count = 0;
    
    while (!g_done.load() || !g_queue.empty()) {
        std::unique_lock<bthread::Mutex> lock(g_mutex);
        
        while (g_queue.empty() && !g_done.load()) {
            // Wait with timeout to check done flag periodically
            timespec ts;
            clock_gettime(CLOCK_REALTIME, &ts);
            ts.tv_nsec += 10000000; // 10ms timeout
            if (ts.tv_nsec >= 1000000000) {
                ts.tv_sec += 1;
                ts.tv_nsec -= 1000000000;
            }
            g_cond.wait_until(lock, ts);
        }
        
        if (!g_queue.empty()) {
            g_queue.pop_back();
            lock.unlock();
            
            // Process item (just count it)
            ++count;
        }
    }
    
    std::cout << "Consumer " << consumer_id << " processed " << count << " items" << std::endl;
    return nullptr;
}

int main(int argc, char* argv[]) {
    // Initialize bthread with multiple worker threads
    const int kNumCores = sysconf(_SC_NPROCESSORS_ONLN);
    bthread_setconcurrency(kNumCores > 0 ? kNumCores : 4);
    
    std::cout << "lib_bthread Producer-Consumer Example" << std::endl;
    std::cout << "Using " << bthread_getconcurrency() << " worker threads" << std::endl;
    
    const int kNumProducers = 3;
    const int kNumConsumers = 2;
    
    std::vector<bthread_t> producers(kNumProducers);
    std::vector<bthread_t> consumers(kNumConsumers);
    
    // Start consumers first
    for (int i = 0; i < kNumConsumers; ++i) {
        bthread_start_background(&consumers[i], nullptr, consumer, 
                                  reinterpret_cast<void*>(i));
    }
    
    // Start producers
    for (int i = 0; i < kNumProducers; ++i) {
        bthread_start_background(&producers[i], nullptr, producer, 
                                  reinterpret_cast<void*>(i));
    }
    
    // Wait for producers to finish
    for (int i = 0; i < kNumProducers; ++i) {
        bthread_join(producers[i], nullptr);
    }
    
    // Signal consumers to finish
    g_done.store(true);
    g_cond.notify_all();
    
    // Wait for consumers to finish
    for (int i = 0; i < kNumConsumers; ++i) {
        bthread_join(consumers[i], nullptr);
    }
    
    std::cout << "All done!" << std::endl;
    return 0;
}
