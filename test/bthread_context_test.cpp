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

// Context switching tests for bthread

#include <gtest/gtest.h>
#include <cstdlib>
#include <utility>
#include "bthread/context.h"

class BthreadContextTest : public ::testing::Test {
public:
    static bthread_fcontext_t fcm;
    static bthread_fcontext_t fc;
};

bthread_fcontext_t BthreadContextTest::fcm = nullptr;
bthread_fcontext_t BthreadContextTest::fc = nullptr;

typedef std::pair<int, int> pair_t;

static void context_func(intptr_t param) {
    pair_t* p = reinterpret_cast<pair_t*>(param);
    p = reinterpret_cast<pair_t*>(
        bthread_jump_fcontext(&BthreadContextTest::fc, 
                              BthreadContextTest::fcm, 
                              static_cast<intptr_t>(p->first + p->second)));
    bthread_jump_fcontext(&BthreadContextTest::fc, 
                          BthreadContextTest::fcm, 
                          static_cast<intptr_t>(p->first + p->second));
}

TEST_F(BthreadContextTest, ContextSanity) {
    fcm = nullptr;
    std::size_t size = 8192;
    void* sp = malloc(size);
    ASSERT_NE(nullptr, sp);

    pair_t p = std::make_pair(2, 7);
    fc = bthread_make_fcontext(static_cast<char*>(sp) + size, size, context_func);
    ASSERT_NE(nullptr, fc);

    int res = static_cast<int>(bthread_jump_fcontext(&fcm, fc, reinterpret_cast<intptr_t>(&p)));
    EXPECT_EQ(9, res);  // 2 + 7

    p = std::make_pair(5, 6);
    res = static_cast<int>(bthread_jump_fcontext(&fcm, fc, reinterpret_cast<intptr_t>(&p)));
    EXPECT_EQ(11, res);  // 5 + 6

    free(sp);
}

TEST_F(BthreadContextTest, MakeContext) {
    std::size_t size = 4096;
    void* sp = malloc(size);
    ASSERT_NE(nullptr, sp);

    auto dummy_func = [](intptr_t) {};
    bthread_fcontext_t ctx = bthread_make_fcontext(
        static_cast<char*>(sp) + size, size, dummy_func);
    EXPECT_NE(nullptr, ctx);

    free(sp);
}

int main(int argc, char** argv) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
