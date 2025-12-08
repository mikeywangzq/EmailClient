cmake_minimum_required(VERSION 3.10)
project(EmailClient VERSION 1.0.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/lib)

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/src)

# 根据平台设置
if(WIN32)
    # Windows特定设置
    add_definitions(-D_WIN32_WINNT=0x0601)
    set(PLATFORM_LIBS ws2_32)
else()
    # Linux/Mac特定设置
    set(PLATFORM_LIBS pthread)
endif()

# 子目录（暂时注释，后续逐步添加）
# add_subdirectory(src/core)
# add_subdirectory(src/cli)

# ============================================================================
# 核心库模块
# ============================================================================

# Socket通信库源文件
set(SOCKET_SOURCES
    src/core/socket/SocketClient.cpp
)

# Base64工具库（静态库）
add_library(base64_lib STATIC
    src/core/utils/Base64.cpp
)
target_include_directories(base64_lib PUBLIC ${CMAKE_SOURCE_DIR}/src)

# ============================================================================
# 测试程序
# ============================================================================

# Socket测试程序
add_executable(test_socket 
    test/test_socket.cpp
    ${SOCKET_SOURCES}
)
target_link_libraries(test_socket ${PLATFORM_LIBS})

# Base64测试程序
add_executable(test_base64 
    test/test_base64.cpp
)
target_link_libraries(test_base64 base64_lib)

# ============================================================================
# 构建信息
# ============================================================================

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Build targets:")
message(STATUS "  - test_socket: Socket通信功能测试")
message(STATUS "  - test_base64: Base64编解码测试")
