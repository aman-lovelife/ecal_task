cmake_minimum_required(VERSION 3.14)
project(ecal_task_mini)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找 eCAL
find_package(eCAL REQUIRED)

# 包含目录
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# 创建库
add_library(ecal_task_mini SHARED
    src/task_server.cpp
    src/task_client.cpp
)

target_link_libraries(ecal_task_mini
    eCAL::core
)

# 创建服务器示例
add_executable(server_demo
    examples/server_demo.cpp
)

target_link_libraries(server_demo
    ecal_task_mini
    eCAL::core
)

# 创建客户端示例
add_executable(client_demo
    examples/client_demo.cpp
)

target_link_libraries(client_demo
    ecal_task_mini
    eCAL::core
)
