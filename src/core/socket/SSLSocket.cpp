/**
 * @file SSLSocket.cpp
 * @brief SSL/TLS加密Socket实现
 * 
 * 实现SSL/TLS加密Socket的核心功能
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "SSLSocket.h"
#include <cstring>
#include <iostream>
#include <sstream>

// ============================================================================
// 构造和析构
// ============================================================================

/**
 * @brief 构造函数
 * 
 * 初始化所有成员变量，并在Windows平台下初始化Winsock
 */
SSLSocket::SSLSocket()
    : m_socket(INVALID_SOCKET_VALUE),
      m_sslContext(nullptr),
      m_ssl(nullptr),
      m_connected(false),
      m_sslEnabled(false),
      m_verifyPeer(false)
#ifdef _WIN32
      , m_wsaInitialized(false)
#endif
{
    std::cout << "[SSLSocket] SSL Socket创建" << std::endl;
    
#ifdef _WIN32
    // Windows下初始化Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) == 0) {
        m_wsaInitialized = true;
        std::cout << "[SSLSocket] Winsock初始化成功" << std::endl;
    } else {
        std::cerr << "[SSLSocket] Winsock初始化失败" << std::endl;
    }
#endif
}

/**
 * @brief 析构函数
 * 
 * 关闭连接，清理SSL资源，并在Windows平台下清理Winsock
 */
SSLSocket::~SSLSocket() {
    std::cout << "[SSLSocket] SSL Socket销毁" << std::endl;
    
    // 关闭连接并清理资源
    close();
    
#ifdef _WIN32
    // Windows下清理Winsock
    if (m_wsaInitialized) {
        WSACleanup();
        m_wsaInitialized = false;
    }
#endif
}

// ============================================================================
// SSL初始化和清理
// ============================================================================

/**
 * @brief 初始化SSL环境
 * 
 * @return true 初始化成功
 * @return false 初始化失败
 * 
 * 执行步骤：
 *  1. 初始化OpenSSL库
 *  2. 创建SSL上下文（使用TLS客户端方法）
 *  3. 配置证书验证
 *  4. 创建SSL对象
 */
bool SSLSocket::initializeSSL() {
    std::cout << "[SSLSocket] 初始化SSL/TLS环境" << std::endl;
    
    // 1. 初始化OpenSSL库（OpenSSL 1.1.0+会自动初始化，但为了兼容性保留）
#if OPENSSL_VERSION_NUMBER < 0x10100000L
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();
#endif
    
    // 2. 创建SSL上下文（使用TLS方法，支持TLS 1.0-1.3）
    const SSL_METHOD* method = TLS_client_method();
    if (!method) {
        setError("无法获取TLS客户端方法");
        return false;
    }
    
    m_sslContext = SSL_CTX_new(method);
    if (!m_sslContext) {
        setError("无法创建SSL上下文: " + getSSLError());
        return false;
    }
    
    std::cout << "[SSLSocket] SSL上下文创建成功" << std::endl;
    
    // 3. 设置证书验证
    if (m_verifyPeer) {
        std::cout << "[SSLSocket] 启用证书验证" << std::endl;
        SSL_CTX_set_verify(m_sslContext, SSL_VERIFY_PEER, nullptr);
        
        // 加载CA证书
        if (!m_certFile.empty()) {
            std::cout << "[SSLSocket] 加载CA证书文件: " << m_certFile << std::endl;
            if (SSL_CTX_load_verify_locations(m_sslContext, m_certFile.c_str(), nullptr) != 1) {
                setError("无法加载CA证书文件: " + getSSLError());
                return false;
            }
        } else if (!m_certPath.empty()) {
            std::cout << "[SSLSocket] 加载CA证书目录: " << m_certPath << std::endl;
            if (SSL_CTX_load_verify_locations(m_sslContext, nullptr, m_certPath.c_str()) != 1) {
                setError("无法加载CA证书目录: " + getSSLError());
                return false;
            }
        } else {
            // 使用系统默认证书路径
            std::cout << "[SSLSocket] 使用系统默认CA证书" << std::endl;
            SSL_CTX_set_default_verify_paths(m_sslContext);
        }
    } else {
        std::cout << "[SSLSocket] 禁用证书验证（不推荐用于生产环境）" << std::endl;
        SSL_CTX_set_verify(m_sslContext, SSL_VERIFY_NONE, nullptr);
    }
    
    // 4. 设置安全选项（禁用旧的不安全协议）
    SSL_CTX_set_options(m_sslContext, SSL_OP_NO_SSLv2 | SSL_OP_NO_SSLv3);
    
    // 5. 创建SSL对象
    m_ssl = SSL_new(m_sslContext);
    if (!m_ssl) {
        setError("无法创建SSL对象: " + getSSLError());
        return false;
    }
    
    std::cout << "[SSLSocket] SSL对象创建成功" << std::endl;
    
    return true;
}

/**
 * @brief 清理SSL资源
 * 
 * 释放SSL对象和SSL上下文
 */
void SSLSocket::cleanupSSL() {
    std::cout << "[SSLSocket] 清理SSL资源" << std::endl;
    
    if (m_ssl) {
        SSL_free(m_ssl);
        m_ssl = nullptr;
    }
    
    if (m_sslContext) {
        SSL_CTX_free(m_sslContext);
        m_sslContext = nullptr;
    }
    
    m_sslEnabled = false;
}

// ============================================================================
// Socket操作
// ============================================================================

/**
 * @brief 创建Socket
 * 
 * @return true 创建成功
 * @return false 创建失败
 */
bool SSLSocket::createSocket() {
    std::cout << "[SSLSocket] 创建Socket" << std::endl;
    
    // 创建TCP socket
    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET_VALUE) {
        setError("无法创建socket: " + getSocketError());
        return false;
    }
    
    // 设置socket选项（禁用Nagle算法，提高实时性）
    int flag = 1;
    setsockopt(m_socket, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag));
    
    std::cout << "[SSLSocket] Socket创建成功" << std::endl;
    return true;
}

/**
 * @brief 连接Socket到服务器
 * 
 * @param host 服务器地址（域名或IP）
 * @param port 端口号
 * @return true 连接成功
 * @return false 连接失败
 * 
 * 支持域名解析和直接IP连接
 */
bool SSLSocket::connectSocket(const std::string& host, int port) {
    std::cout << "[SSLSocket] 连接到 " << host << ":" << port << std::endl;
    
    // 保存主机名（用于证书验证）
    m_hostname = host;
    
    // 1. 解析主机地址
    struct hostent* server = gethostbyname(host.c_str());
    if (!server) {
        setError("无法解析主机: " + host + " (" + getSocketError() + ")");
        return false;
    }
    
    std::cout << "[SSLSocket] 主机解析成功" << std::endl;
    
    // 2. 设置服务器地址结构
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(static_cast<uint16_t>(port));
    memcpy(&serverAddr.sin_addr.s_addr, server->h_addr, server->h_length);
    
    // 3. 连接到服务器
    if (::connect(m_socket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        setError("连接失败: " + getSocketError());
        return false;
    }
    
    std::cout << "[SSLSocket] Socket连接成功" << std::endl;
    return true;
}

/**
 * @brief 关闭Socket
 */
void SSLSocket::closeSocket() {
    if (m_socket != INVALID_SOCKET_VALUE) {
        std::cout << "[SSLSocket] 关闭Socket" << std::endl;
        
#ifdef _WIN32
        closesocket(m_socket);
#else
        ::close(m_socket);
#endif
        m_socket = INVALID_SOCKET_VALUE;
    }
}

// ============================================================================
// 连接管理
// ============================================================================

/**
 * @brief 连接到服务器
 * 
 * @param host 服务器地址
 * @param port 端口号
 * @param useSSL 是否立即启用SSL
 * @return true 连接成功
 * @return false 连接失败
 */
bool SSLSocket::connect(const std::string& host, int port, bool useSSL) {
    std::cout << "[SSLSocket] 连接请求: " << host << ":" << port 
              << (useSSL ? " (直接SSL)" : " (明文)") << std::endl;
    
    // 1. 创建socket
    if (!createSocket()) {
        return false;
    }
    
    // 2. 连接到服务器
    if (!connectSocket(host, port)) {
        closeSocket();
        return false;
    }
    
    m_connected = true;
    std::cout << "[SSLSocket] 连接建立成功" << std::endl;
    
    // 3. 如果需要SSL，立即进行SSL握手
    if (useSSL) {
        if (!upgradeToSSL()) {
            close();
            return false;
        }
    }
    
    return true;
}

/**
 * @brief 升级为SSL连接（STARTTLS）
 * 
 * @return true 升级成功
 * @return false 升级失败
 */
bool SSLSocket::upgradeToSSL() {
    std::cout << "[SSLSocket] 升级到SSL/TLS连接" << std::endl;
    
    if (!m_connected) {
        setError("尚未建立连接");
        return false;
    }
    
    if (m_sslEnabled) {
        std::cout << "[SSLSocket] SSL已启用，无需重复升级" << std::endl;
        return true;
    }
    
    // 1. 初始化SSL
    if (!initializeSSL()) {
        return false;
    }
    
    // 2. 将socket绑定到SSL
    if (SSL_set_fd(m_ssl, m_socket) != 1) {
        setError("无法绑定socket到SSL: " + getSSLError());
        cleanupSSL();
        return false;
    }
    
    std::cout << "[SSLSocket] Socket绑定到SSL成功" << std::endl;
    
    // 3. 设置SNI（Server Name Indication）
    if (!m_hostname.empty()) {
        SSL_set_tlsext_host_name(m_ssl, m_hostname.c_str());
        std::cout << "[SSLSocket] 设置SNI: " << m_hostname << std::endl;
    }
    
    // 4. 执行SSL握手
    if (!performSSLHandshake()) {
        cleanupSSL();
        return false;
    }
    
    m_sslEnabled = true;
    std::cout << "[SSLSocket] SSL/TLS连接建立成功" << std::endl;
    
    // 5. 验证证书（如果启用）
    if (m_verifyPeer) {
        if (!verifyCertificate(m_hostname)) {
            std::cerr << "[SSLSocket] 证书验证失败（警告）" << std::endl;
            // 注意：这里仅警告，不中断连接
            // 如果需要严格验证，可以返回false
        }
    }
    
    return true;
}

bool SSLSocket::attachAndUpgradeSocket(int socket_fd, const std::string& hostname) {
    std::cout << "[SSLSocket] 接管socket并升级为SSL（STARTTLS）" << std::endl;
    std::cout << "[SSLSocket] Socket FD: " << socket_fd << ", 主机: " << hostname << std::endl;
    
    // 1. 保存socket句柄和主机名
    m_socket = socket_fd;
    m_hostname = hostname;
    m_connected = true;
    
    // 2. 初始化SSL
    if (!initializeSSL()) {
        return false;
    }
    
    // 3. 将socket绑定到SSL
    if (SSL_set_fd(m_ssl, m_socket) != 1) {
        setError("无法绑定socket到SSL: " + getSSLError());
        cleanupSSL();
        return false;
    }
    
    std::cout << "[SSLSocket] Socket绑定到SSL成功" << std::endl;
    
    // 4. 设置SNI（Server Name Indication）
    if (!hostname.empty()) {
        SSL_set_tlsext_host_name(m_ssl, hostname.c_str());
        std::cout << "[SSLSocket] 设置SNI: " << hostname << std::endl;
    }
    
    // 5. 执行SSL握手
    if (!performSSLHandshake()) {
        cleanupSSL();
        m_connected = false;
        return false;
    }
    
    m_sslEnabled = true;
    std::cout << "[SSLSocket] STARTTLS升级成功！" << std::endl;
    
    // 6. 验证证书（如果启用）
    if (m_verifyPeer) {
        if (!verifyCertificate(hostname)) {
            std::cerr << "[SSLSocket] 证书验证失败（警告）" << std::endl;
        }
    }
    
    return true;
}

/**
 * @brief 关闭连接
 */
void SSLSocket::close() {
    std::cout << "[SSLSocket] 关闭连接" << std::endl;
    
    if (m_sslEnabled && m_ssl) {
        // 发送SSL关闭通知
        SSL_shutdown(m_ssl);
    }
    
    // 清理SSL资源
    cleanupSSL();
    
    // 关闭socket
    closeSocket();
    
    m_connected = false;
    m_sslEnabled = false;
}

/**
 * @brief 检查连接状态
 * 
 * @return true 已连接
 * @return false 未连接
 */
bool SSLSocket::isConnected() const {
    return m_connected;
}

// ============================================================================
// SSL配置
// ============================================================================

/**
 * @brief 设置是否验证服务器证书
 * 
 * @param verify true=验证，false=不验证
 */
void SSLSocket::setVerifyPeer(bool verify) {
    m_verifyPeer = verify;
    std::cout << "[SSLSocket] 证书验证: " << (verify ? "启用" : "禁用") << std::endl;
}

/**
 * @brief 设置CA证书文件路径
 * 
 * @param certFile 证书文件路径
 */
void SSLSocket::setCertificateFile(const std::string& certFile) {
    m_certFile = certFile;
    std::cout << "[SSLSocket] 设置CA证书文件: " << certFile << std::endl;
}

/**
 * @brief 设置CA证书目录
 * 
 * @param certDir 证书目录路径
 */
void SSLSocket::setCertificatePath(const std::string& certDir) {
    m_certPath = certDir;
    std::cout << "[SSLSocket] 设置CA证书目录: " << certDir << std::endl;
}

// ============================================================================
// SSL握手和验证
// ============================================================================

/**
 * @brief 执行SSL握手
 * 
 * @return true 握手成功
 * @return false 握手失败
 */
bool SSLSocket::performSSLHandshake() {
    std::cout << "[SSLSocket] 执行SSL握手..." << std::endl;
    
    int result = SSL_connect(m_ssl);
    if (result != 1) {
        int sslError = SSL_get_error(m_ssl, result);
        std::stringstream ss;
        ss << "SSL握手失败 (错误码: " << sslError << "): " << getSSLError();
        setError(ss.str());
        return false;
    }
    
    // 获取协议版本
    const char* version = SSL_get_version(m_ssl);
    std::cout << "[SSLSocket] SSL握手成功，协议版本: " << version << std::endl;
    
    // 获取加密套件
    const char* cipher = SSL_get_cipher(m_ssl);
    if (cipher) {
        std::cout << "[SSLSocket] 加密套件: " << cipher << std::endl;
    }
    
    return true;
}

/**
 * @brief 验证服务器证书
 * 
 * @param hostname 服务器主机名
 * @return true 验证通过
 * @return false 验证失败
 */
bool SSLSocket::verifyCertificate(const std::string& hostname) {
    std::cout << "[SSLSocket] 验证服务器证书..." << std::endl;
    
    // 1. 获取证书
    X509* cert = SSL_get_peer_certificate(m_ssl);
    if (!cert) {
        setError("服务器未提供证书");
        return false;
    }
    
    // 2. 验证证书链
    long verifyResult = SSL_get_verify_result(m_ssl);
    if (verifyResult != X509_V_OK) {
        std::stringstream ss;
        ss << "证书验证失败: " << X509_verify_cert_error_string(verifyResult);
        setError(ss.str());
        X509_free(cert);
        return false;
    }
    
    std::cout << "[SSLSocket] 证书验证通过" << std::endl;
    
    // 3. 显示证书信息
    char subjectName[256];
    X509_NAME_oneline(X509_get_subject_name(cert), subjectName, sizeof(subjectName));
    std::cout << "[SSLSocket] 证书主题: " << subjectName << std::endl;
    
    char issuerName[256];
    X509_NAME_oneline(X509_get_issuer_name(cert), issuerName, sizeof(issuerName));
    std::cout << "[SSLSocket] 证书颁发者: " << issuerName << std::endl;
    
    X509_free(cert);
    return true;
}

// ============================================================================
// 错误处理
// ============================================================================

/**
 * @brief 设置错误信息
 * 
 * @param error 错误描述
 */
void SSLSocket::setError(const std::string& error) {
    m_lastError = error;
    std::cerr << "[SSLSocket] 错误: " << error << std::endl;
}

/**
 * @brief 获取OpenSSL错误信息
 * 
 * @return std::string 错误描述
 */
std::string SSLSocket::getSSLError() {
    unsigned long err = ERR_get_error();
    if (err == 0) {
        return "未知SSL错误";
    }
    
    char buffer[256];
    ERR_error_string_n(err, buffer, sizeof(buffer));
    return std::string(buffer);
}

/**
 * @brief 获取系统Socket错误信息
 * 
 * @return std::string 错误描述
 */
std::string SSLSocket::getSocketError() {
#ifdef _WIN32
    int errorCode = WSAGetLastError();
    char buffer[256];
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                   nullptr, errorCode, 0, buffer, sizeof(buffer), nullptr);
    return std::string(buffer);
#else
    return std::string(strerror(errno));
#endif
}

/**
 * @brief 获取最后的错误信息
 * 
 * @return std::string 错误描述
 */
std::string SSLSocket::getLastError() const {
    return m_lastError;
}

// ============================================================================
// 数据传输
// ============================================================================

/**
 * @brief 发送数据
 * 
 * @param data 要发送的数据
 * @return true 发送成功
 * @return false 发送失败
 * 
 * 根据是否启用SSL选择不同的发送方式：
 *  - SSL启用：使用SSL_write()
 *  - SSL未启用：使用普通send()
 */
bool SSLSocket::send(const std::string& data) {
    if (!m_connected) {
        setError("未连接到服务器");
        return false;
    }
    
    if (data.empty()) {
        return true;  // 空数据，直接返回成功
    }
    
    std::cout << "[SSLSocket] 发送数据 (" << data.length() << " 字节)" << std::endl;
    
    if (m_sslEnabled) {
        // SSL加密发送
        int sent = SSL_write(m_ssl, data.c_str(), static_cast<int>(data.length()));
        
        if (sent <= 0) {
            int sslError = SSL_get_error(m_ssl, sent);
            std::stringstream ss;
            
            switch (sslError) {
                case SSL_ERROR_WANT_WRITE:
                    ss << "SSL发送需要重试（WANT_WRITE）";
                    break;
                case SSL_ERROR_WANT_READ:
                    ss << "SSL发送需要读取（WANT_READ）";
                    break;
                case SSL_ERROR_SYSCALL:
                    ss << "SSL发送系统调用错误: " << getSocketError();
                    break;
                case SSL_ERROR_SSL:
                    ss << "SSL发送协议错误: " << getSSLError();
                    break;
                case SSL_ERROR_ZERO_RETURN:
                    ss << "SSL连接已关闭";
                    m_connected = false;
                    break;
                default:
                    ss << "SSL发送失败，错误码: " << sslError;
                    break;
            }
            
            setError(ss.str());
            return false;
        }
        
        if (sent != static_cast<int>(data.length())) {
            std::cerr << "[SSLSocket] 警告: 只发送了 " << sent << "/" << data.length() << " 字节" << std::endl;
        }
        
        std::cout << "[SSLSocket] SSL发送成功 (" << sent << " 字节)" << std::endl;
        return true;
        
    } else {
        // 明文发送
        int sent = ::send(m_socket, data.c_str(), static_cast<int>(data.length()), 0);
        
        if (sent <= 0) {
            setError("发送失败: " + getSocketError());
            return false;
        }
        
        if (sent != static_cast<int>(data.length())) {
            std::cerr << "[SSLSocket] 警告: 只发送了 " << sent << "/" << data.length() << " 字节" << std::endl;
        }
        
        std::cout << "[SSLSocket] 明文发送成功 (" << sent << " 字节)" << std::endl;
        return true;
    }
}

/**
 * @brief 接收数据
 * 
 * @param buffer 接收缓冲区
 * @param bufferSize 缓冲区大小
 * @return int 实际接收的字节数，-1表示错误，0表示连接关闭
 * 
 * 根据是否启用SSL选择不同的接收方式：
 *  - SSL启用：使用SSL_read()
 *  - SSL未启用：使用普通recv()
 */
int SSLSocket::receive(char* buffer, int bufferSize) {
    if (!m_connected) {
        setError("未连接到服务器");
        return -1;
    }
    
    if (!buffer || bufferSize <= 0) {
        setError("无效的缓冲区参数");
        return -1;
    }
    
    if (m_sslEnabled) {
        // SSL加密接收
        int received = SSL_read(m_ssl, buffer, bufferSize);
        
        if (received < 0) {
            int sslError = SSL_get_error(m_ssl, received);
            
            // WANT_READ 和 WANT_WRITE 不是真正的错误，只是表示需要重试
            if (sslError == SSL_ERROR_WANT_READ || sslError == SSL_ERROR_WANT_WRITE) {
                return 0;  // 暂时没有数据
            }
            
            std::stringstream ss;
            
            switch (sslError) {
                case SSL_ERROR_SYSCALL:
                    ss << "SSL接收系统调用错误: " << getSocketError();
                    break;
                case SSL_ERROR_SSL:
                    ss << "SSL接收协议错误: " << getSSLError();
                    break;
                case SSL_ERROR_ZERO_RETURN:
                    ss << "SSL连接已关闭";
                    m_connected = false;
                    return 0;  // 连接正常关闭
                default:
                    ss << "SSL接收失败，错误码: " << sslError;
                    break;
            }
            
            setError(ss.str());
            return -1;
        }
        
        if (received == 0) {
            std::cout << "[SSLSocket] SSL连接已关闭" << std::endl;
            m_connected = false;
        } else {
            std::cout << "[SSLSocket] SSL接收 " << received << " 字节" << std::endl;
        }
        
        return received;
        
    } else {
        // 明文接收
        int received = ::recv(m_socket, buffer, bufferSize, 0);
        
        if (received < 0) {
            setError("接收失败: " + getSocketError());
            return -1;
        }
        
        if (received == 0) {
            std::cout << "[SSLSocket] 连接已关闭" << std::endl;
            m_connected = false;
        } else {
            std::cout << "[SSLSocket] 明文接收 " << received << " 字节" << std::endl;
        }
        
        return received;
    }
}

/**
 * @brief 带超时的接收数据
 * 
 * @param buffer 接收缓冲区
 * @param bufferSize 缓冲区大小
 * @param timeoutSeconds 超时时间（秒）
 * @return int 实际接收的字节数，-1表示错误或超时
 */
int SSLSocket::receiveWithTimeout(char* buffer, int bufferSize, int timeoutSeconds) {
    if (!m_connected) {
        setError("未连接到服务器");
        return -1;
    }
    
    if (!buffer || bufferSize <= 0) {
        setError("无效的缓冲区参数");
        return -1;
    }
    
    std::cout << "[SSLSocket] 接收数据（超时: " << timeoutSeconds << "秒）" << std::endl;
    
    // 设置socket超时
    struct timeval timeout;
    timeout.tv_sec = timeoutSeconds;
    timeout.tv_usec = 0;
    
    if (setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, 
                   (char*)&timeout, sizeof(timeout)) < 0) {
        std::cerr << "[SSLSocket] 警告: 无法设置接收超时" << std::endl;
    }
    
    // 接收数据
    int received = receive(buffer, bufferSize);
    
    // 恢复为阻塞模式（取消超时）
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, 
               (char*)&timeout, sizeof(timeout));
    
    if (received < 0) {
        // 检查是否是超时
#ifdef _WIN32
        if (WSAGetLastError() == WSAETIMEDOUT) {
#else
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
#endif
            setError("接收超时");
            std::cout << "[SSLSocket] 接收超时" << std::endl;
        }
    }
    
    return received;
}

