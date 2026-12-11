find_package(Qt6 REQUIRED COMPONENTS Test)
add_executable(tst_wird tst_wird.cpp)
target_link_libraries(tst_wird PRIVATE wird_core Qt6::Test)
target_compile_definitions(tst_wird PRIVATE WIRD_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
add_test(NAME tst_wird COMMAND tst_wird)

if(BUILD_DAEMON)
    add_executable(tst_ipc tst_ipc.cpp
        ${CMAKE_SOURCE_DIR}/daemon/src/runtime_info.h
        ${CMAKE_SOURCE_DIR}/daemon/src/runtime_info.cpp
    )
    target_include_directories(tst_ipc PRIVATE
        ${CMAKE_SOURCE_DIR}/daemon/src
        ${CMAKE_SOURCE_DIR}/shared
    )
    target_link_libraries(tst_ipc PRIVATE Qt6::Core Qt6::Network Qt6::Test)
    target_compile_definitions(tst_ipc PRIVATE
        WIRD_DAEMON_PATH="$<TARGET_FILE:wird-daemon>"
    )
    add_dependencies(tst_ipc wird-daemon)
    add_test(NAME tst_ipc COMMAND tst_ipc)
endif()

if(BUILD_CLIENT AND BUILD_DAEMON)
    add_executable(tst_client tst_client.cpp)
    target_include_directories(tst_client PRIVATE ${CMAKE_SOURCE_DIR}/client/src)
    target_link_libraries(tst_client PRIVATE wird_client Qt6::Test)
    target_compile_definitions(tst_client PRIVATE
        WIRD_DAEMON_PATH="$<TARGET_FILE:wird-daemon>"
    )
    add_dependencies(tst_client wird-daemon)
    add_test(NAME tst_client COMMAND tst_client)
endif()
