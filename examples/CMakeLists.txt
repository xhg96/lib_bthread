# Example programs CMakeLists.txt

add_executable(hello_world hello_world.cpp)
target_link_libraries(hello_world
    bthread_static
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    ${OPENSSL_SSL_LIBRARY}
    ${OPENSSL_CRYPTO_LIBRARY}
    ${PROTOBUF_LIBRARIES}
    dl
    rt
)

add_executable(producer_consumer producer_consumer.cpp)
target_link_libraries(producer_consumer
    bthread_static
    ${CMAKE_THREAD_LIBS_INIT}
    ${GFLAGS_LIBRARIES}
    ${OPENSSL_SSL_LIBRARY}
    ${OPENSSL_CRYPTO_LIBRARY}
    ${PROTOBUF_LIBRARIES}
    dl
    rt
)
