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

// Mutex tests for bthread

#include <gtest/gtest.h>
#include <atomic>
#include <vector>
#include "bthread/bthread.h"
#include "bthread/mutex.h"

class BthreadMutexTest : public ::testing::Test {
protected:
    void SetUp() override {
        const int kNumCores = sysconf(_SC_NPROCESSORS_ONLN);
        if (kNumCores > 0) {
            bthread_setconcurrency(kNumCores);
        }
    }
};

TEST_F(BthreadMutexTest, MutexInitAndDestroy) {
    bthread_mutex_t mutex;
    ASSERT_EQ(0, bthread_mutex_init(&mutex, nullptr));
    ASSERT_EQ(0, bthread_mutex_destroy(&mutex));
}

TEST_F(BthreadMutexTest, LockAndUnlock) {
    bthread_mutex_t mutex;
    ASSERT_EQ(0, bthread_mutex_init(&mutex, nullptr));
    
    ASSERT_EQ(0, bthread_mutex_lock(&mutex));
    ASSERT_EQ(0, bthread_mutex_unlock(&mutex));
    
    ASSERT_EQ(0, bthread_mutex_destroy(&mutex));
}

TEST_F(BthreadMutexTest, TryLock) {
    bthread_mutex_t mutex;
    ASSERT_EQ(0, bthread_mutex_init(&mutex, nullptr));
    
    ASSERT_EQ(0, bthread_mutex_trylock(&mutex));
    // Should fail because already locked
    ASSERT_NE(0, bthread_mutex_trylock(&mutex));
    ASSERT_EQ(0, bthread_mutex_unlock(&mutex));
    
    ASSERT_EQ(0, bthread_mutex_destroy(&mutex));
}

struct MutexTestArgs {
    bthread_mutex_t* mutex;
    std::atomic<int>* counter;
    int iterations;
};

void* mutex_increment_func(void* arg) {
    MutexTestArgs* args = static_cast<MutexTestArgs*>(arg);
    for (int i = 0; i < args->iterations; ++i) {
        bthread_mutex_lock(args->mutex);
        args->counter->fetch_add(1);
        bthread_mutex_unlock(args->mutex);
    }
    return nullptr;
}

TEST_F(BthreadMutexTest, ConcurrentAccess) {
    const int kNumThreads = 10;
    const int kIterations = 1000;
    
    bthread_mutex_t mutex;
    std::atomic<int> counter{0};
    ASSERT_EQ(0, bthread_mutex_init(&mutex, nullptr));
    
    MutexTestArgs args{&mutex, &counter, kIterations};
    bthread_t tids[kNumThreads];
    
    for (int i = 0; i < kNumThreads; ++i) {
        ASSERT_EQ(0, bthread_start_background(&tids[i], nullptr, 
                                               mutex_increment_func, &args));
    }
    
    for (int i = 0; i < kNumThreads; ++i) {
        ASSERT_EQ(0, bthread_join(tids[i], nullptr));
    }
    
    EXPECT_EQ(kNumThreads * kIterations, counter.load());
    ASSERT_EQ(0, bthread_mutex_destroy(&mutex));
}

TEST_F(BthreadMutexTest, MutexWrapper) {
    bthread::Mutex mutex;
    
    mutex.lock();
    EXPECT_FALSE(mutex.try_lock());
    mutex.unlock();
    
    EXPECT_TRUE(mutex.try_lock());
    mutex.unlock();
}

TEST_F(BthreadMutexTest, ScopedLock) {
    bthread::Mutex mutex;
    
    {
        std::lock_guard<bthread::Mutex> lock(mutex);
        EXPECT_FALSE(mutex.try_lock());
    }
    
    EXPECT_TRUE(mutex.try_lock());
    mutex.unlock();
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
