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

// Example: Simple "Hello World" with bthread

#include <iostream>
#include "bthread/bthread.h"

void* say_hello(void* arg) {
    const char* name = static_cast<const char*>(arg);
    std::cout << "Hello from bthread! My name is: " << name << std::endl;
    
    // Sleep for a bit
    bthread_usleep(100000);  // 100ms
    
    std::cout << name << " is done!" << std::endl;
    return nullptr;
}

int main() {
    std::cout << "=== lib_bthread Hello World Example ===" << std::endl;
    
    // Set concurrency
    bthread_setconcurrency(4);
    
    bthread_t tid1, tid2, tid3;
    
    // Start multiple bthreads
    bthread_start_background(&tid1, nullptr, say_hello, (void*)"Alice");
    bthread_start_background(&tid2, nullptr, say_hello, (void*)"Bob");
    bthread_start_background(&tid3, nullptr, say_hello, (void*)"Charlie");
    
    // Wait for all bthreads to complete
    bthread_join(tid1, nullptr);
    bthread_join(tid2, nullptr);
    bthread_join(tid3, nullptr);
    
    std::cout << "All bthreads completed!" << std::endl;
    return 0;
}
