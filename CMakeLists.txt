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

# ============================================================================
# 平台特定配置
# ============================================================================

# macOS特定配置
if(APPLE)
    # macOS可能需要指定OpenSSL路径
    # Homebrew OpenSSL 3.x 路径
    if(EXISTS "/opt/homebrew/opt/openssl@3")
        set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
    elseif(EXISTS "/usr/local/opt/openssl@3")
        set(OPENSSL_ROOT_DIR "/usr/local/opt/openssl@3")
    elseif(EXISTS "/usr/local/opt/openssl")
        set(OPENSSL_ROOT_DIR "/usr/local/opt/openssl")
    endif()
    message(STATUS "macOS detected, OpenSSL root: ${OPENSSL_ROOT_DIR}")
endif()

# Windows特定配置
if(WIN32)
    # Windows特定设置
    add_definitions(-D_WIN32_WINNT=0x0601)
    set(PLATFORM_LIBS ws2_32 crypt32)  # crypt32用于Windows证书存储
else()
    # Linux/Mac特定设置
    set(PLATFORM_LIBS pthread)
endif()

# ============================================================================
# 查找OpenSSL库
# ============================================================================

find_package(OpenSSL REQUIRED)

if(OPENSSL_FOUND)
    message(STATUS "")
    message(STATUS "OpenSSL found:")
    message(STATUS "  - Version:        ${OPENSSL_VERSION}")
    message(STATUS "  - Include dir:    ${OPENSSL_INCLUDE_DIR}")
    message(STATUS "  - SSL library:    ${OPENSSL_SSL_LIBRARY}")
    message(STATUS "  - Crypto library: ${OPENSSL_CRYPTO_LIBRARY}")
    message(STATUS "  - Libraries:      ${OPENSSL_LIBRARIES}")
    message(STATUS "")
    
    # 添加OpenSSL包含目录
    include_directories(${OPENSSL_INCLUDE_DIR})
else()
    message(FATAL_ERROR "OpenSSL not found! Please install OpenSSL development package:")
    message(FATAL_ERROR "  - macOS:   brew install openssl")
    message(FATAL_ERROR "  - Ubuntu:  sudo apt-get install libssl-dev")
    message(FATAL_ERROR "  - CentOS:  sudo yum install openssl-devel")
    message(FATAL_ERROR "  - Windows: vcpkg install openssl")
endif()

# ============================================================================
# 核心库模块
# ============================================================================

# 邮件客户端核心库（包含所有核心功能模块 + SSL支持）
add_library(email_core STATIC
    # Socket通信模块
    src/core/socket/SocketClient.cpp
    src/core/socket/SSLSocket.cpp        # SSL/TLS加密Socket
    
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
    ${OPENSSL_INCLUDE_DIR}               # OpenSSL头文件
)

# 链接核心库的依赖
target_link_libraries(email_core 
    ${PLATFORM_LIBS}                     # 平台相关库
    OpenSSL::SSL                         # OpenSSL SSL库
    OpenSSL::Crypto                      # OpenSSL Crypto库
)

# ============================================================================
# CLI命令行界面程序
# ============================================================================

# 邮件客户端主程序（命令行交互界面）
add_executable(email_client
    src/cli/main.cpp
    src/cli/EmailClient.cpp
    src/cli/ConfigManager.cpp
)

# 设置CLI程序的包含目录
target_include_directories(email_client PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/cli
    ${OPENSSL_INCLUDE_DIR}
)

# 链接CLI程序的依赖
target_link_libraries(email_client 
    email_core                           # 核心功能库
)

# 设置输出目录
set_target_properties(email_client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin
)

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

# Socket通信测试程序（明文Socket测试）
add_executable(test_socket 
    test/test_socket.cpp
)
target_link_libraries(test_socket email_core)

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

# SSL/TLS加密连接测试程序
add_executable(test_ssl 
    test/test_ssl.cpp
)
target_link_libraries(test_ssl email_core)

# ============================================================================
# 构建信息
# ============================================================================

message(STATUS "")
message(STATUS "======================================================================")
message(STATUS "  EmailClient 邮件客户端项目配置")
message(STATUS "======================================================================")
message(STATUS "")
message(STATUS "Build Configuration:")
message(STATUS "  - Build type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  - C++ Compiler:     ${CMAKE_CXX_COMPILER}")
message(STATUS "  - C++ Standard:     C++${CMAKE_CXX_STANDARD}")
message(STATUS "  - Platform:         ${CMAKE_SYSTEM_NAME}")
message(STATUS "  - Platform libs:    ${PLATFORM_LIBS}")
message(STATUS "")
message(STATUS "Core Libraries:")
message(STATUS "  - email_core:       邮件客户端核心库")
message(STATUS "                      (Socket + SSL + Base64 + MIME + SMTP + POP3)")
message(STATUS "")
message(STATUS "Main Program:")
message(STATUS "  - email_client:     邮件客户端主程序（命令行交互界面）")
message(STATUS "")
message(STATUS "Test Programs:")
message(STATUS "  - test_socket:      Socket通信功能测试（明文）")
message(STATUS "  - test_base64:      Base64编解码测试")
message(STATUS "  - test_smtp:        SMTP邮件发送测试（支持SSL/STARTTLS）")
message(STATUS "  - test_pop3:        POP3邮件接收测试（支持SSL）")
message(STATUS "  - test_mime:        MIME邮件解析测试")
message(STATUS "  - test_ssl:         SSL/TLS加密连接测试")
message(STATUS "")
message(STATUS "Output Directories:")
message(STATUS "  - Executables:      ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "  - Libraries:        ${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}")
message(STATUS "")
message(STATUS "======================================================================")
message(STATUS "")
