cmake_minimum_required(VERSION 3.10)
project(xwr-rpc)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出详细信息（可选）
set(CMAKE_VERBOSE_MAKEFILE ON)

# 查找包（vcpkg 自动处理）
find_package(spdlog REQUIRED)
find_package(fmt REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(Threads REQUIRED)

# ===================== 关键修复：正确收集所有源文件 =====================
file(GLOB_RECURSE SOURCES
    "${PROJECT_SOURCE_DIR}/utils/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/load_config/*.cpp"
    "${PROJECT_SOURCE_DIR}/rpc_src/core/*.cpp"
)

# 创建可执行文件
add_executable(rpc ${SOURCES})

# ===================== 关键修复：正确链接库 =====================
target_link_libraries(rpc 
    PRIVATE 
    spdlog::spdlog
    fmt::fmt
    Threads::Threads
    nlohmann_json::nlohmann_json
)

# 自动添加头文件包含路径（不需要手动 link 文件夹！）
target_include_directories(rpc 
    PRIVATE
    ${PROJECT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/utils
    ${PROJECT_SOURCE_DIR}/rpc_src/load_config
    ${PROJECT_SOURCE_DIR}/rpc_src/core
)

# 输出到项目根目录
set_target_properties(rpc PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}
)