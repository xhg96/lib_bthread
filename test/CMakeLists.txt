# Test CMakeLists.txt for lib_bthread

# Download and build GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.12.1
)
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/src)

# Basic bthread test
add_executable(bthread_basic_test
    ${PROJECT_SOURCE_DIR}/test/bthread_basic_test.cpp
)
target_link_libraries(bthread_basic_test
    bthread_static
    gtest
    gtest_main
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    dl
    rt
)
add_test(NAME bthread_basic_test COMMAND bthread_basic_test)

# Context test
add_executable(bthread_context_test
    ${PROJECT_SOURCE_DIR}/test/bthread_context_test.cpp
)
target_link_libraries(bthread_context_test
    bthread_static
    gtest
    gtest_main
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    dl
    rt
)
add_test(NAME bthread_context_test COMMAND bthread_context_test)

# Mutex test  
add_executable(bthread_mutex_test
    ${PROJECT_SOURCE_DIR}/test/bthread_mutex_test.cpp
)
target_link_libraries(bthread_mutex_test
    bthread_static
    gtest
    gtest_main
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    dl
    rt
)
add_test(NAME bthread_mutex_test COMMAND bthread_mutex_test)

# Concurrency test
add_executable(bthread_concurrency_test
    ${PROJECT_SOURCE_DIR}/test/bthread_concurrency_test.cpp
)
target_link_libraries(bthread_concurrency_test
    bthread_static
    gtest
    gtest_main
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    dl
    rt
)
add_test(NAME bthread_concurrency_test COMMAND bthread_concurrency_test)

# Countdown event test
add_executable(bthread_countdown_test
    ${PROJECT_SOURCE_DIR}/test/bthread_countdown_test.cpp
)
target_link_libraries(bthread_countdown_test
    bthread_static
    gtest
    gtest_main
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    dl
    rt
)
add_test(NAME bthread_countdown_test COMMAND bthread_countdown_test)
