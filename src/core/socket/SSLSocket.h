/**
 * @file SSLSocket.h
 * @brief SSL/TLS加密Socket封装类
 * 
 * 支持SSL/TLS加密的Socket通信，用于安全连接到邮件服务器
 * 
 * 功能特性：
 *  - 直接SSL连接（如SMTP 465、POP3 995）
 *  - STARTTLS升级（如SMTP 587、POP3 110）
 *  - 跨平台支持（Windows/Linux/macOS）
 *  - 证书验证（可选）
 *  - 错误处理和日志
 * 
 * 使用OpenSSL库实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef SSL_SOCKET_H
#define SSL_SOCKET_H

#include <string>
#include <cstring>

// OpenSSL头文件
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/bio.h>
#include <openssl/x509v3.h>

// 跨平台Socket定义
#ifdef _WIN32
    // Windows平台
    #ifndef _WIN32_WINNT
        #define _WIN32_WINNT 0x0601  // Windows 7+
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #pragma comment(lib, "libssl.lib")
    #pragma comment(lib, "libcrypto.lib")
    
    typedef SOCKET SocketHandle;
    #define INVALID_SOCKET_VALUE INVALID_SOCKET
    #define SOCKET_ERROR_CODE WSAGetLastError()
#else
    // Linux/macOS平台
    #include <sys/socket.h>
    #include <sys/types.h>
    #include <netinet/in.h>
    #include <netinet/tcp.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <netdb.h>
    #include <errno.h>
    #include <fcntl.h>
    
    typedef int SocketHandle;
    #define INVALID_SOCKET_VALUE -1
    #define SOCKET_ERROR_CODE errno
#endif

/**
 * @class SSLSocket
 * @brief SSL/TLS加密Socket封装类
 * 
 * 封装了OpenSSL的SSL/TLS功能，提供安全的网络通信能力。
 * 支持两种加密模式：
 *  1. 直接SSL连接：连接后立即进行SSL握手
 *  2. STARTTLS升级：先明文连接，后升级为加密连接
 * 
 * 使用示例：
 * @code
 * // 示例1：直接SSL连接到Gmail SMTP服务器
 * SSLSocket sslSock;
 * if (sslSock.connect("smtp.gmail.com", 465, true)) {
 *     sslSock.send("EHLO client\r\n");
 *     char buffer[1024];
 *     sslSock.receive(buffer, sizeof(buffer));
 * }
 * 
 * // 示例2：使用STARTTLS连接到QQ SMTP服务器
 * SSLSocket sslSock2;
 * if (sslSock2.connect("smtp.qq.com", 587, false)) {
 *     sslSock2.send("EHLO client\r\n");
 *     // 接收服务器响应...
 *     sslSock2.send("STARTTLS\r\n");
 *     // 接收服务器响应...
 *     if (sslSock2.upgradeToSSL()) {
 *         sslSock2.send("EHLO client\r\n");  // 重新发送EHLO
 *     }
 * }
 * @endcode
 */
class SSLSocket {
public:
    /**
     * @brief 构造函数
     * 
     * 初始化SSL/TLS环境和成员变量
     */
    SSLSocket();
    
    /**
     * @brief 析构函数
     * 
     * 自动清理SSL资源和关闭连接
     */
    ~SSLSocket();

    // ========================================================================
    // 连接管理
    // ========================================================================
    
    /**
     * @brief 连接到服务器
     * 
     * @param host 服务器地址（域名或IP）
     * @param port 端口号
     * @param useSSL 是否立即使用SSL（true=直接SSL，false=明文连接）
     * @return true 连接成功
     * @return false 连接失败，调用getLastError()获取错误信息
     * 
     * 如果useSSL为true，连接后会立即进行SSL握手。
     * 如果useSSL为false，建立明文连接，可以后续调用upgradeToSSL()升级。
     */
    bool connect(const std::string& host, int port, bool useSSL = true);
    
    /**
     * @brief 升级为SSL连接（STARTTLS）
     * 
     * @return true 升级成功
     * @return false 升级失败
     * 
     * 用于STARTTLS场景：
     *  1. 先以明文模式连接（useSSL=false）
     *  2. 发送STARTTLS命令
     *  3. 服务器响应准备就绪
     *  4. 调用此方法升级为SSL连接
     */
    bool upgradeToSSL();
    
    /**
     * @brief 接管已有的socket并升级为SSL（用于STARTTLS）
     * 
     * @param socket_fd 已连接的socket文件描述符
     * @param hostname 服务器主机名（用于SNI和证书验证）
     * @return true 升级成功
     * @return false 升级失败
     * 
     * 用于STARTTLS场景，在已有明文socket上建立SSL连接
     */
    bool attachAndUpgradeSocket(int socket_fd, const std::string& hostname);
    
    /**
     * @brief 关闭连接
     * 
     * 关闭SSL连接和底层Socket，释放资源
     */
    void close();
    
    /**
     * @brief 检查连接状态
     * 
     * @return true 已连接
     * @return false 未连接
     */
    bool isConnected() const;

    // ========================================================================
    // 数据传输
    // ========================================================================
    
    /**
     * @brief 发送数据
     * 
     * @param data 要发送的数据
     * @return true 发送成功
     * @return false 发送失败
     * 
     * 如果启用了SSL，使用SSL_write()；否则使用普通send()
     */
    bool send(const std::string& data);
    
    /**
     * @brief 接收数据
     * 
     * @param buffer 接收缓冲区
     * @param bufferSize 缓冲区大小
     * @return int 实际接收的字节数，-1表示失败，0表示连接关闭
     * 
     * 如果启用了SSL，使用SSL_read()；否则使用普通recv()
     * 
     * 注意：此方法会阻塞直到接收到数据或发生错误
     */
    int receive(char* buffer, int bufferSize);
    
    /**
     * @brief 带超时的接收数据
     * 
     * @param buffer 接收缓冲区
     * @param bufferSize 缓冲区大小
     * @param timeoutSeconds 超时时间（秒）
     * @return int 实际接收的字节数，-1表示失败或超时
     */
    int receiveWithTimeout(char* buffer, int bufferSize, int timeoutSeconds);

    // ========================================================================
    // SSL配置
    // ========================================================================
    
    /**
     * @brief 设置是否验证服务器证书
     * 
     * @param verify true=验证证书，false=不验证
     * 
     * 生产环境建议设置为true以提高安全性。
     * 测试环境可以设置为false跳过证书验证。
     * 
     * 注意：必须在connect()之前调用
     */
    void setVerifyPeer(bool verify);
    
    /**
     * @brief 设置CA证书文件路径
     * 
     * @param certFile CA证书文件路径（PEM格式）
     * 
     * 用于验证服务器证书的CA证书。
     * 如果不设置，使用系统默认的CA证书。
     * 
     * 注意：必须在connect()之前调用
     */
    void setCertificateFile(const std::string& certFile);
    
    /**
     * @brief 设置CA证书目录
     * 
     * @param certDir CA证书目录路径
     * 
     * 用于验证服务器证书的CA证书目录。
     * 
     * 注意：必须在connect()之前调用
     */
    void setCertificatePath(const std::string& certDir);

    // ========================================================================
    // 错误处理
    // ========================================================================
    
    /**
     * @brief 获取最后的错误信息
     * 
     * @return std::string 错误描述
     */
    std::string getLastError() const;

private:
    // ========================================================================
    // 初始化和清理
    // ========================================================================
    
    /**
     * @brief 初始化SSL环境
     * 
     * @return true 初始化成功
     * @return false 初始化失败
     */
    bool initializeSSL();
    
    /**
     * @brief 清理SSL资源
     */
    void cleanupSSL();

    // ========================================================================
    // Socket操作
    // ========================================================================
    
    /**
     * @brief 创建Socket
     * 
     * @return true 创建成功
     * @return false 创建失败
     */
    bool createSocket();
    
    /**
     * @brief 连接Socket到服务器
     * 
     * @param host 服务器地址
     * @param port 端口号
     * @return true 连接成功
     * @return false 连接失败
     */
    bool connectSocket(const std::string& host, int port);
    
    /**
     * @brief 关闭Socket
     */
    void closeSocket();

    // ========================================================================
    // SSL握手和验证
    // ========================================================================
    
    /**
     * @brief 执行SSL握手
     * 
     * @return true 握手成功
     * @return false 握手失败
     */
    bool performSSLHandshake();
    
    /**
     * @brief 验证服务器证书
     * 
     * @param hostname 服务器主机名
     * @return true 验证通过
     * @return false 验证失败
     */
    bool verifyCertificate(const std::string& hostname);

    // ========================================================================
    // 错误处理辅助
    // ========================================================================
    
    /**
     * @brief 设置错误信息
     * 
     * @param error 错误描述
     */
    void setError(const std::string& error);
    
    /**
     * @brief 获取OpenSSL错误信息
     * 
     * @return std::string OpenSSL错误描述
     */
    std::string getSSLError();
    
    /**
     * @brief 获取系统Socket错误信息
     * 
     * @return std::string Socket错误描述
     */
    std::string getSocketError();

    // ========================================================================
    // 成员变量
    // ========================================================================
    
    SocketHandle m_socket;          ///< Socket句柄
    SSL_CTX* m_sslContext;          ///< SSL上下文
    SSL* m_ssl;                     ///< SSL连接对象
    
    bool m_connected;               ///< 连接状态
    bool m_sslEnabled;              ///< SSL是否已启用
    bool m_verifyPeer;              ///< 是否验证服务器证书
    
    std::string m_hostname;         ///< 服务器主机名（用于证书验证）
    std::string m_certFile;         ///< CA证书文件路径
    std::string m_certPath;         ///< CA证书目录路径
    std::string m_lastError;        ///< 最后的错误信息

#ifdef _WIN32
    bool m_wsaInitialized;          ///< WSA是否已初始化（Windows）
#endif

    // ========================================================================
    // 禁用拷贝和赋值
    // ========================================================================
    
    SSLSocket(const SSLSocket&) = delete;
    SSLSocket& operator=(const SSLSocket&) = delete;
};

#endif // SSL_SOCKET_H

