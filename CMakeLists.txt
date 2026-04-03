cmake_minimum_required(VERSION 3.10)
project(xwr-rpc)

# 确保使用 vcpkg
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()


set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出详细信息
set(CMAKE_VERBOSE_MAKEFILE ON)

# 查找包（vcpkg 自动处理）
find_package(spdlog CONFIG REQUIRED)
find_package(fmt CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(protobuf CONFIG REQUIRED)
find_package(zstd CONFIG REQUIRED)

# find_package(zookeeper CONFIG REQUIRED)

# 查找系统 zookeeper 库（vcpkg 没有安装）
find_path(ZOOKEEPER_INCLUDE_DIR NAMES zookeeper/zookeeper.h)
find_library(ZOOKEEPER_LIBRARY NAMES zookeeper_mt)

# 收集所有源文件
file(GLOB_RECURSE SOURCES
    "${PROJECT_SOURCE_DIR}/utils/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/load_config/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/registry/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/conn_balancer/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/thread_pool/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/compress_data/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/encrypt/*.cpp"
    "${PROJECT_SOURCE_DIR}/protos/*.cc"
    "${PROJECT_SOURCE_DIR}/rpc_src/serializer/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/protocol/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/core/*.cpp"

    "${PROJECT_SOURCE_DIR}/test/*.cpp"
)

# 创建可执行文件
add_executable(rpc_test ${SOURCES})

# 链接库
target_link_libraries(rpc_test 
    PRIVATE 
    spdlog::spdlog
    fmt::fmt
    Threads::Threads
    nlohmann_json::nlohmann_json
    protobuf::libprotobuf
    zstd
    ${ZOOKEEPER_LIBRARY}

)

# 自动添加头文件包含路径
target_include_directories(rpc_test 
    PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/utils
    ${PROJECT_SOURCE_DIR}/rpc_src/load_config
    ${PROJECT_SOURCE_DIR}/rpc_src/core
    ${PROJECT_SOURCE_DIR}/rpc_src/registry
    ${PROJECT_SOURCE_DIR}/rpc_src/conn_balancer
    ${PROJECT_SOURCE_DIR}/rpc_src/thread_pool
    ${PROJECT_SOURCE_DIR}/rpc_src/compress_data
    ${PROJECT_SOURCE_DIR}/rpc_src/encrypt
    ${PROJECT_SOURCE_DIR}/protos
    ${PROJECT_SOURCE_DIR}/rpc_src/serializer
    ${PROJECT_SOURCE_DIR}/rpc_src/protocol
    ${PROJECT_SOURCE_DIR}/rpc_src/service
)

# cmake .. -DCMAKE_TOOLCHAIN_FILE=/home/ubuntu/vcpkg/scripts/buildsystems/vcpkg.cmake # 通过该命令可以让CMake自动使用vcpkg