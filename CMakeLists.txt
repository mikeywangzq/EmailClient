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

# 邮件客户端核心库（包含所有核心功能模块）
add_library(email_core STATIC
    # Socket通信模块
    src/core/socket/SocketClient.cpp
    
    # 工具类
    src/core/utils/Base64.cpp
    src/core/utils/MIMEParser.cpp
    
    # 协议客户端
    src/core/protocol/SMTPClient.cpp
    src/core/protocol/POP3Client.cpp
)

# 设置核心库的包含目录
target_include_directories(email_core PUBLIC 
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core
)

# 链接平台相关库
target_link_libraries(email_core ${PLATFORM_LIBS})

# ============================================================================
# 独立模块库（用于单独测试）
# ============================================================================

# Base64工具库（独立版本，用于Base64单独测试）
add_library(base64_lib STATIC
    src/core/utils/Base64.cpp
)
target_include_directories(base64_lib PUBLIC ${CMAKE_SOURCE_DIR}/src)

# Socket源文件集合（用于Socket单独测试）
set(SOCKET_SOURCES
    src/core/socket/SocketClient.cpp
)

# ============================================================================
# 测试程序
# ============================================================================

# Socket通信测试程序
add_executable(test_socket 
    test/test_socket.cpp
    ${SOCKET_SOURCES}
)
target_link_libraries(test_socket ${PLATFORM_LIBS})

# Base64编解码测试程序
add_executable(test_base64 
    test/test_base64.cpp
)
target_link_libraries(test_base64 base64_lib)

# SMTP客户端测试程序
add_executable(test_smtp 
    test/test_smtp.cpp
)
target_link_libraries(test_smtp email_core)

# POP3客户端测试程序
add_executable(test_pop3 
    test/test_pop3.cpp
)
target_link_libraries(test_pop3 email_core)

# MIME解析器测试程序
add_executable(test_mime 
    test/test_mime.cpp
)
target_link_libraries(test_mime email_core)

# ============================================================================
# 构建信息
# ============================================================================

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Platform libraries: ${PLATFORM_LIBS}")
message(STATUS "")
message(STATUS "Core library:")
message(STATUS "  - email_core: 邮件客户端核心库（Socket + Base64 + MIME + SMTP + POP3）")
message(STATUS "")
message(STATUS "Test programs:")
message(STATUS "  - test_socket: Socket通信功能测试")
message(STATUS "  - test_base64: Base64编解码测试")
message(STATUS "  - test_smtp:   SMTP邮件发送测试")
message(STATUS "  - test_pop3:   POP3邮件接收测试")
message(STATUS "  - test_mime:   MIME邮件解析测试")
