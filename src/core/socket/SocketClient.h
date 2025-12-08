/**
 * @file SocketClient.h
 * @brief 跨平台Socket客户端封装类
 * @author mikey
 * @date 2025-12-08
 * 
 * 本文件提供了一个跨平台的Socket客户端实现，支持Windows和Linux/macOS系统。
 * 使用RAII原则管理Socket资源，确保资源的正确释放。
 */

#ifndef SOCKET_CLIENT_H
#define SOCKET_CLIENT_H

#include <string>
#include <cstdint>

// 前向声明SSLSocket类（避免循环依赖）
class SSLSocket;

// 平台相关的头文件和类型定义
#ifdef _WIN32
    // Windows平台
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    
    typedef SOCKET SocketHandle;
    #define INVALID_SOCKET_HANDLE INVALID_SOCKET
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
    #include <fcntl.h>
    #include <errno.h>
    
    typedef int SocketHandle;
    #define INVALID_SOCKET_HANDLE (-1)
    #define SOCKET_ERROR_CODE errno
    
#endif

namespace EmailClient {
namespace Core {
namespace Socket {

/**
 * @class SocketClient
 * @brief 封装TCP Socket客户端功能的类
 * 
 * 提供跨平台的Socket通信功能，包括连接、发送、接收和关闭操作。
 * 该类遵循RAII原则，在析构时自动关闭Socket连接。
 * 
 * 使用示例：
 * @code
 * SocketClient client;
 * if (client.connect("smtp.example.com", 25)) {
 *     client.send("HELO\r\n");
 *     std::string response;
 *     client.receive(response, 1024);
 *     client.close();
 * }
 * @endcode
 */
class SocketClient {
public:
    /**
     * @brief 默认构造函数
     * 
     * 初始化Socket客户端，在Windows平台上会初始化WSA。
     */
    SocketClient();
    
    /**
     * @brief 析构函数
     * 
     * 自动关闭Socket连接并清理资源，在Windows平台上会清理WSA。
     */
    ~SocketClient();
    
    // 禁用拷贝构造和拷贝赋值（RAII资源管理）
    SocketClient(const SocketClient&) = delete;
    SocketClient& operator=(const SocketClient&) = delete;
    
    // 支持移动语义（C++11）
    SocketClient(SocketClient&& other) noexcept;
    SocketClient& operator=(SocketClient&& other) noexcept;
    
    /**
     * @brief 连接到指定的服务器
     * 
     * @param host 服务器地址（可以是IP地址或域名）
     * @param port 服务器端口号
     * @param useSSL 是否使用SSL/TLS加密连接（默认false，保持向后兼容）
     * @return true 连接成功
     * @return false 连接失败，可通过getLastError()获取错误信息
     * 
     * @note 如果已经存在连接，会先关闭旧连接再建立新连接
     * @note useSSL=true时会使用SSL直接连接，useSSL=false时使用明文连接
     */
    bool connect(const std::string& host, uint16_t port, bool useSSL = false);
    
    /**
     * @brief 将当前连接升级为SSL连接（STARTTLS）
     * 
     * @return true 升级成功
     * @return false 升级失败或当前已是SSL连接
     * 
     * @note 仅用于STARTTLS场景：先明文连接，发送STARTTLS命令后升级为SSL
     */
    bool upgradeToSSL();
    
    /**
     * @brief 发送数据到服务器
     * 
     * @param data 要发送的数据
     * @return true 发送成功
     * @return false 发送失败，可通过getLastError()获取错误信息
     * 
     * @note 必须先调用connect()成功后才能发送数据
     */
    bool send(const std::string& data);
    
    /**
     * @brief 发送原始数据到服务器
     * 
     * @param data 要发送的数据缓冲区指针
     * @param length 数据长度（字节）
     * @return true 发送成功
     * @return false 发送失败，可通过getLastError()获取错误信息
     */
    bool send(const char* data, size_t length);
    
    /**
     * @brief 从服务器接收数据
     * 
     * @param buffer 用于存储接收数据的字符串引用
     * @param maxLength 最多接收的字节数
     * @param timeoutMs 超时时间（毫秒），0表示阻塞等待，默认5000ms
     * @return true 接收成功（接收到至少1字节数据）
     * @return false 接收失败或超时，可通过getLastError()获取错误信息
     * 
     * @note 接收到的数据会追加到buffer中
     */
    bool receive(std::string& buffer, size_t maxLength, int timeoutMs = 5000);
    
    /**
     * @brief 从服务器接收数据到原始缓冲区
     * 
     * @param buffer 用于存储接收数据的缓冲区指针
     * @param maxLength 缓冲区大小（字节）
     * @param bytesReceived 实际接收到的字节数（输出参数）
     * @param timeoutMs 超时时间（毫秒），0表示阻塞等待，默认5000ms
     * @return true 接收成功
     * @return false 接收失败或超时，可通过getLastError()获取错误信息
     */
    bool receive(char* buffer, size_t maxLength, size_t& bytesReceived, int timeoutMs = 5000);
    
    /**
     * @brief 关闭Socket连接
     * 
     * 关闭当前的Socket连接并释放相关资源。
     * 该方法是幂等的，可以多次调用而不会产生副作用。
     */
    void close();
    
    /**
     * @brief 检查是否已连接到服务器
     * 
     * @return true 当前已连接
     * @return false 当前未连接
     */
    bool isConnected() const;
    
    /**
     * @brief 获取最后一次操作的错误信息
     * 
     * @return std::string 错误信息描述
     * 
     * @note 当操作返回false时，调用此方法获取详细错误信息
     */
    std::string getLastError() const;
    
    /**
     * @brief 设置Socket选项
     * 
     * @param keepAlive 是否启用TCP Keep-Alive
     * @param noDelay 是否禁用Nagle算法（启用TCP_NODELAY）
     * @return true 设置成功
     * @return false 设置失败
     */
    bool setSocketOptions(bool keepAlive = true, bool noDelay = true);
    
    /**
     * @brief 设置SSL证书验证选项
     * 
     * @param verify true=验证服务器证书，false=不验证（默认）
     * 
     * @note 必须在connect()之前调用
     * @note 测试环境可以禁用验证，生产环境建议启用
     */
    void setSSLVerifyPeer(bool verify);
    
    /**
     * @brief 设置SSL CA证书文件路径
     * 
     * @param certFile CA证书文件路径
     * 
     * @note 必须在connect()之前调用
     */
    void setSSLCertificateFile(const std::string& certFile);
    
    /**
     * @brief 检查当前是否使用SSL连接
     * 
     * @return true 正在使用SSL
     * @return false 未使用SSL（明文连接）
     */
    bool isSSLEnabled() const;

private:
    /**
     * @brief 初始化Windows Socket库（仅Windows平台）
     * 
     * @return true 初始化成功
     * @return false 初始化失败
     */
    bool initializeWSA();
    
    /**
     * @brief 清理Windows Socket库（仅Windows平台）
     */
    void cleanupWSA();
    
    /**
     * @brief 解析主机名为IP地址
     * 
     * @param host 主机名或IP地址
     * @param resolvedIP 解析后的IP地址（输出参数）
     * @return true 解析成功
     * @return false 解析失败
     */
    bool resolveHostname(const std::string& host, std::string& resolvedIP);
    
    /**
     * @brief 设置Socket超时选项
     * 
     * @param timeoutMs 超时时间（毫秒）
     * @return true 设置成功
     * @return false 设置失败
     */
    bool setReceiveTimeout(int timeoutMs);
    
    /**
     * @brief 更新错误信息
     * 
     * @param errorMsg 错误信息描述
     */
    void setLastError(const std::string& errorMsg);
    
    /**
     * @brief 从系统错误码获取错误信息
     * 
     * @param errorCode 系统错误码
     * @return std::string 错误信息描述
     */
    std::string getSystemErrorMessage(int errorCode) const;

private:
    SocketHandle m_socket;              ///< Socket句柄
    bool m_connected;                   ///< 连接状态标志
    std::string m_lastError;            ///< 最后一次错误信息
    
    struct sockaddr_in m_serverAddr;    ///< 服务器地址信息
    std::string m_host;                 ///< 连接的主机名/IP
    uint16_t m_port;                    ///< 连接的端口号
    
    // SSL支持
    SSLSocket* m_sslSocket;             ///< SSL Socket对象指针（仅在使用SSL时创建）
    bool m_useSSL;                      ///< 是否使用SSL连接
    bool m_sslVerifyPeer;               ///< 是否验证SSL证书
    std::string m_sslCertFile;          ///< SSL CA证书文件路径
    
#ifdef _WIN32
    bool m_wsaInitialized;              ///< WSA初始化状态标志（仅Windows）
#endif
};

} // namespace Socket
} // namespace Core
} // namespace EmailClient

#endif // SOCKET_CLIENT_H

