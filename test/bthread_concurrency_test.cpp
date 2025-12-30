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

// Concurrency and parallel execution tests for bthread

#include <gtest/gtest.h>
#include <atomic>
#include <vector>
#include <chrono>
#include "bthread/bthread.h"

class BthreadConcurrencyTest : public ::testing::Test {
protected:
    void SetUp() override {
        const int kNumCores = sysconf(_SC_NPROCESSORS_ONLN);
        if (kNumCores > 0) {
            bthread_setconcurrency(kNumCores);
        }
    }
};

TEST_F(BthreadConcurrencyTest, SetConcurrency) {
    int old = bthread_getconcurrency();
    EXPECT_GT(old, 0);
    
    ASSERT_EQ(0, bthread_setconcurrency(4));
    // Note: concurrency can only increase
    if (old < 4) {
        EXPECT_EQ(4, bthread_getconcurrency());
    }
}

struct WorkItem {
    std::atomic<int>* counter;
    int work_amount;
};

void* cpu_intensive_work(void* arg) {
    WorkItem* item = static_cast<WorkItem*>(arg);
    volatile int dummy = 0;
    for (int i = 0; i < item->work_amount; ++i) {
        dummy += i;
    }
    item->counter->fetch_add(1);
    return nullptr;
}

TEST_F(BthreadConcurrencyTest, ParallelExecution) {
    const int kNumTasks = 100;
    const int kWorkAmount = 10000;
    
    std::atomic<int> counter{0};
    std::vector<bthread_t> tids(kNumTasks);
    std::vector<WorkItem> items(kNumTasks);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < kNumTasks; ++i) {
        items[i] = {&counter, kWorkAmount};
        ASSERT_EQ(0, bthread_start_background(&tids[i], nullptr, 
                                               cpu_intensive_work, &items[i]));
    }
    
    for (int i = 0; i < kNumTasks; ++i) {
        ASSERT_EQ(0, bthread_join(tids[i], nullptr));
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    EXPECT_EQ(kNumTasks, counter.load());
    std::cout << "Completed " << kNumTasks << " tasks in " 
              << duration.count() << "ms" << std::endl;
}

void* sleep_and_count(void* arg) {
    std::atomic<int>* counter = static_cast<std::atomic<int>*>(arg);
    bthread_usleep(10000);  // 10ms
    counter->fetch_add(1);
    return nullptr;
}

TEST_F(BthreadConcurrencyTest, ManyConcurrentSleeps) {
    const int kNumTasks = 50;
    
    std::atomic<int> counter{0};
    std::vector<bthread_t> tids(kNumTasks);
    
    auto start = std::chrono::high_resolution_clock::now();
    
    for (int i = 0; i < kNumTasks; ++i) {
        ASSERT_EQ(0, bthread_start_background(&tids[i], nullptr, 
                                               sleep_and_count, &counter));
    }
    
    for (int i = 0; i < kNumTasks; ++i) {
        ASSERT_EQ(0, bthread_join(tids[i], nullptr));
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    EXPECT_EQ(kNumTasks, counter.load());
    // Should complete faster than kNumTasks * 10ms if truly concurrent
    std::cout << "Completed " << kNumTasks << " sleep tasks in " 
              << duration.count() << "ms" << std::endl;
}

void* nested_bthread_func(void* arg) {
    int depth = reinterpret_cast<intptr_t>(arg);
    if (depth <= 0) {
        return nullptr;
    }
    
    bthread_t tid;
    bthread_start_background(&tid, nullptr, nested_bthread_func, 
                              reinterpret_cast<void*>(depth - 1));
    bthread_join(tid, nullptr);
    
    return nullptr;
}

TEST_F(BthreadConcurrencyTest, NestedBthreads) {
    const int kDepth = 5;
    
    bthread_t tid;
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, nested_bthread_func, 
                                          reinterpret_cast<void*>(kDepth)));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
    // Test passes if nested bthreads complete without deadlock
    SUCCEED();
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
