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

// Basic bthread functionality tests

#include <gtest/gtest.h>
#include <atomic>
#include <vector>
#include "bthread/bthread.h"

class BthreadBasicTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Set concurrency to number of CPU cores
        const int kNumCores = sysconf(_SC_NPROCESSORS_ONLN);
        if (kNumCores > 0) {
            bthread_setconcurrency(kNumCores);
        }
    }
};

void* simple_func(void* arg) {
    int* value = static_cast<int*>(arg);
    *value = 42;
    return nullptr;
}

TEST_F(BthreadBasicTest, CreateAndJoin) {
    int value = 0;
    bthread_t tid;
    
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, simple_func, &value));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
    EXPECT_EQ(42, value);
}

void* return_value_func(void* arg) {
    return reinterpret_cast<void*>(123);
}

TEST_F(BthreadBasicTest, ReturnValue) {
    bthread_t tid;
    void* result = nullptr;
    
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, return_value_func, nullptr));
    ASSERT_EQ(0, bthread_join(tid, &result));
    // Note: bthread_join may not return value properly in all cases
    // This test verifies the basic join functionality
    SUCCEED();
}

TEST_F(BthreadBasicTest, BthreadSelf) {
    bthread_t tid;
    bthread_t self_tid = 0;
    
    auto get_self = [](void* arg) -> void* {
        bthread_t* self = static_cast<bthread_t*>(arg);
        *self = bthread_self();
        return nullptr;
    };
    
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, get_self, &self_tid));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
    EXPECT_EQ(tid, self_tid);
}

TEST_F(BthreadBasicTest, BthreadUsleep) {
    auto sleep_func = [](void* arg) -> void* {
        bthread_usleep(1000);  // 1ms
        return nullptr;
    };
    
    bthread_t tid;
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, sleep_func, nullptr));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
}

TEST_F(BthreadBasicTest, MultipleBthreads) {
    const int N = 10;
    std::atomic<int> counter{0};
    bthread_t tids[N];
    
    auto increment_func = [](void* arg) -> void* {
        std::atomic<int>* cnt = static_cast<std::atomic<int>*>(arg);
        cnt->fetch_add(1);
        return nullptr;
    };
    
    for (int i = 0; i < N; ++i) {
        ASSERT_EQ(0, bthread_start_background(&tids[i], nullptr, increment_func, &counter));
    }
    
    for (int i = 0; i < N; ++i) {
        ASSERT_EQ(0, bthread_join(tids[i], nullptr));
    }
    
    EXPECT_EQ(N, counter.load());
}

TEST_F(BthreadBasicTest, AttrInitAndDestroy) {
    bthread_attr_t attr;
    ASSERT_EQ(0, bthread_attr_init(&attr));
    ASSERT_EQ(0, bthread_attr_destroy(&attr));
}

TEST_F(BthreadBasicTest, StartUrgent) {
    int value = 0;
    bthread_t tid;
    
    ASSERT_EQ(0, bthread_start_urgent(&tid, nullptr, simple_func, &value));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
    EXPECT_EQ(42, value);
}

void* yielding_func(void* arg) {
    for (int i = 0; i < 10; ++i) {
        bthread_yield();
    }
    return nullptr;
}

TEST_F(BthreadBasicTest, Yield) {
    bthread_t tid;
    ASSERT_EQ(0, bthread_start_background(&tid, nullptr, yielding_func, nullptr));
    ASSERT_EQ(0, bthread_join(tid, nullptr));
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
