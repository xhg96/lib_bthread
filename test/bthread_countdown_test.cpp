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

// Countdown event tests for bthread

#include <gtest/gtest.h>
#include <atomic>
#include "bthread/bthread.h"
#include "bthread/countdown_event.h"

class BthreadCountdownTest : public ::testing::Test {
protected:
    void SetUp() override {
        const int kNumCores = sysconf(_SC_NPROCESSORS_ONLN);
        if (kNumCores > 0) {
            bthread_setconcurrency(kNumCores);
        }
    }
};

TEST_F(BthreadCountdownTest, BasicCountdown) {
    bthread::CountdownEvent event(1);
    
    // Signal first, then wait should return immediately
    event.signal();
    
    EXPECT_EQ(0, event.wait());
}

TEST_F(BthreadCountdownTest, MultipleSignals) {
    const int kCount = 5;
    bthread::CountdownEvent event(kCount);
    
    for (int i = 0; i < kCount; ++i) {
        event.signal();
    }
    
    EXPECT_EQ(0, event.wait());
}

struct CountdownArgs {
    bthread::CountdownEvent* event;
    std::atomic<int>* counter;
};

void* signal_and_count(void* arg) {
    CountdownArgs* args = static_cast<CountdownArgs*>(arg);
    args->counter->fetch_add(1);
    args->event->signal();
    return nullptr;
}

TEST_F(BthreadCountdownTest, ConcurrentSignals) {
    const int kNumThreads = 10;
    
    bthread::CountdownEvent event(kNumThreads);
    std::atomic<int> counter{0};
    CountdownArgs args{&event, &counter};
    
    std::vector<bthread_t> tids(kNumThreads);
    
    for (int i = 0; i < kNumThreads; ++i) {
        ASSERT_EQ(0, bthread_start_background(&tids[i], nullptr, 
                                               signal_and_count, &args));
    }
    
    EXPECT_EQ(0, event.wait());
    EXPECT_EQ(kNumThreads, counter.load());
    
    for (int i = 0; i < kNumThreads; ++i) {
        ASSERT_EQ(0, bthread_join(tids[i], nullptr));
    }
}

TEST_F(BthreadCountdownTest, Reset) {
    bthread::CountdownEvent event(1);
    
    event.signal();
    EXPECT_EQ(0, event.wait());
    
    event.reset(2);
    event.signal();
    event.signal();
    EXPECT_EQ(0, event.wait());
}

TEST_F(BthreadCountdownTest, AddCount) {
    bthread::CountdownEvent event(1);
    
    event.add_count(2);  // Now count is 3
    
    event.signal();
    event.signal();
    event.signal();
    
    EXPECT_EQ(0, event.wait());
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
