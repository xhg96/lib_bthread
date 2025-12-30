# Benchmark programs
set(BENCHMARK_LINK_LIBS bthread ${GFLAGS_LIBRARY} ${OPENSSL_CRYPTO_LIBRARY} ${OPENSSL_SSL_LIBRARY} ${PROTOBUF_LIBRARIES} pthread dl)

# Context switch benchmark
add_executable(bthread_switch_benchmark bthread_switch_benchmark.cpp)
target_link_libraries(bthread_switch_benchmark ${BENCHMARK_LINK_LIBS})

# Creation benchmark
add_executable(bthread_creation_benchmark bthread_creation_benchmark.cpp)
target_link_libraries(bthread_creation_benchmark ${BENCHMARK_LINK_LIBS})

# Mutex benchmark
add_executable(bthread_mutex_benchmark bthread_mutex_benchmark.cpp)
target_link_libraries(bthread_mutex_benchmark ${BENCHMARK_LINK_LIBS})
