/**
 * @file SocketClient.cpp
 * @brief 跨平台Socket客户端实现
 * @author mikey
 * @date 2025-12-08
 */

#include "SocketClient.h"
#include "SSLSocket.h"  // 添加SSL支持
#include <cstring>
#include <sstream>
#include <iostream>

#ifdef _WIN32
    #include <ws2tcpip.h>
#else
    #include <sys/select.h>
    #include <sys/time.h>
#endif

namespace EmailClient {
namespace Core {
namespace Socket {

// ============================================================================
// 构造函数和析构函数
// ============================================================================

SocketClient::SocketClient()
    : m_socket(INVALID_SOCKET_HANDLE)
    , m_connected(false)
    , m_lastError("")
    , m_host("")
    , m_port(0)
    , m_sslSocket(nullptr)      // SSL支持：初始化为nullptr
    , m_useSSL(false)           // SSL支持：默认不使用SSL
    , m_sslVerifyPeer(false)    // SSL支持：默认不验证证书
    , m_sslCertFile("")         // SSL支持：证书文件路径为空
#ifdef _WIN32
    , m_wsaInitialized(false)
#endif
{
    // 清零服务器地址结构
    std::memset(&m_serverAddr, 0, sizeof(m_serverAddr));
    
#ifdef _WIN32
    // Windows平台：初始化WSA
    if (!initializeWSA()) {
        std::cerr << "[SocketClient] WSA初始化失败: " << m_lastError << std::endl;
    } else {
        std::cout << "[SocketClient] WSA初始化成功" << std::endl;
    }
#else
    std::cout << "[SocketClient] Socket客户端已创建（Linux/macOS）" << std::endl;
#endif
}

SocketClient::~SocketClient() {
    // 关闭连接
    close();
    
    // 清理SSL Socket对象
    if (m_sslSocket) {
        delete m_sslSocket;
        m_sslSocket = nullptr;
    }
    
#ifdef _WIN32
    // Windows平台：清理WSA
    cleanupWSA();
    std::cout << "[SocketClient] WSA已清理" << std::endl;
#else
    std::cout << "[SocketClient] Socket客户端已销毁" << std::endl;
#endif
}

// ============================================================================
// 移动语义实现
// ============================================================================

SocketClient::SocketClient(SocketClient&& other) noexcept
    : m_socket(other.m_socket)
    , m_connected(other.m_connected)
    , m_lastError(std::move(other.m_lastError))
    , m_serverAddr(other.m_serverAddr)
    , m_host(std::move(other.m_host))
    , m_port(other.m_port)
    , m_sslSocket(other.m_sslSocket)        // SSL支持
    , m_useSSL(other.m_useSSL)              // SSL支持
    , m_sslVerifyPeer(other.m_sslVerifyPeer)  // SSL支持
    , m_sslCertFile(std::move(other.m_sslCertFile))  // SSL支持
#ifdef _WIN32
    , m_wsaInitialized(other.m_wsaInitialized)
#endif
{
    // 将被移动对象置为无效状态
    other.m_socket = INVALID_SOCKET_HANDLE;
    other.m_connected = false;
    other.m_sslSocket = nullptr;  // SSL支持：防止double free
    other.m_useSSL = false;
#ifdef _WIN32
    other.m_wsaInitialized = false;
#endif
}

SocketClient& SocketClient::operator=(SocketClient&& other) noexcept {
    if (this != &other) {
        // 先关闭当前连接
        close();
        
        // 移动资源
        m_socket = other.m_socket;
        m_connected = other.m_connected;
        m_lastError = std::move(other.m_lastError);
        m_serverAddr = other.m_serverAddr;
        m_host = std::move(other.m_host);
        m_port = other.m_port;
#ifdef _WIN32
        m_wsaInitialized = other.m_wsaInitialized;
#endif
        
        // 将被移动对象置为无效状态
        other.m_socket = INVALID_SOCKET_HANDLE;
        other.m_connected = false;
#ifdef _WIN32
        other.m_wsaInitialized = false;
#endif
    }
    return *this;
}

// ============================================================================
// 公共接口实现
// ============================================================================

bool SocketClient::connect(const std::string& host, uint16_t port, bool useSSL) {
    std::cout << "[SocketClient] 尝试连接到 " << host << ":" << port 
              << (useSSL ? " (SSL)" : " (明文)") << std::endl;
    
    // 如果已经连接，先关闭旧连接
    if (m_connected) {
        std::cout << "[SocketClient] 关闭现有连接" << std::endl;
        close();
    }
    
    // 保存连接参数
    m_host = host;
    m_port = port;
    m_useSSL = useSSL;
    
    // 如果使用SSL，委托给SSLSocket处理
    if (useSSL) {
        std::cout << "[SocketClient] 使用SSL模式连接" << std::endl;
        
        // 创建SSLSocket对象（如果还没有）
        if (!m_sslSocket) {
            m_sslSocket = new SSLSocket();
        }
        
        // 配置SSL选项
        m_sslSocket->setVerifyPeer(m_sslVerifyPeer);
        if (!m_sslCertFile.empty()) {
            m_sslSocket->setCertificateFile(m_sslCertFile);
        }
        
        // 连接（直接SSL）
        if (m_sslSocket->connect(host, static_cast<int>(port), true)) {
            m_connected = true;
            std::cout << "[SocketClient] SSL连接成功！" << std::endl;
            return true;
        } else {
            m_lastError = m_sslSocket->getLastError();
            std::cerr << "[SocketClient] SSL连接失败: " << m_lastError << std::endl;
            return false;
        }
    }
    
    // 明文连接（原有逻辑）
    std::cout << "[SocketClient] 使用明文模式连接" << std::endl;
    
    // 步骤1: 解析主机名
    std::string resolvedIP;
    if (!resolveHostname(host, resolvedIP)) {
        return false; // 错误信息已在resolveHostname中设置
    }
    std::cout << "[SocketClient] 域名解析成功: " << host << " -> " << resolvedIP << std::endl;
    
    // 步骤2: 创建Socket
    m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (m_socket == INVALID_SOCKET_HANDLE) {
        int errorCode = SOCKET_ERROR_CODE;
        setLastError("创建Socket失败: " + getSystemErrorMessage(errorCode));
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    std::cout << "[SocketClient] Socket创建成功" << std::endl;
    
    // 步骤3: 设置服务器地址结构
    std::memset(&m_serverAddr, 0, sizeof(m_serverAddr));
    m_serverAddr.sin_family = AF_INET;
    m_serverAddr.sin_port = htons(port);
    
#ifdef _WIN32
    m_serverAddr.sin_addr.s_addr = inet_addr(resolvedIP.c_str());
#else
    if (inet_pton(AF_INET, resolvedIP.c_str(), &m_serverAddr.sin_addr) <= 0) {
        setLastError("无效的IP地址格式: " + resolvedIP);
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        close();
        return false;
    }
#endif
    
    // 步骤4: 连接到服务器
    std::cout << "[SocketClient] 正在连接..." << std::endl;
    int result = ::connect(m_socket, 
                          reinterpret_cast<struct sockaddr*>(&m_serverAddr), 
                          sizeof(m_serverAddr));
    
    if (result < 0) {
        int errorCode = SOCKET_ERROR_CODE;
        setLastError("连接服务器失败: " + getSystemErrorMessage(errorCode));
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        close();
        return false;
    }
    
    m_connected = true;
    std::cout << "[SocketClient] 连接成功！" << std::endl;
    
    // 步骤5: 设置Socket选项
    setSocketOptions(true, true);
    
    return true;
}

bool SocketClient::send(const std::string& data) {
    return send(data.c_str(), data.length());
}

bool SocketClient::send(const char* data, size_t length) {
    if (!m_connected) {
        setLastError("未连接到服务器");
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (data == nullptr || length == 0) {
        setLastError("发送数据为空");
        return false;
    }
    
    // SSL模式：使用SSLSocket发送
    if (m_useSSL && m_sslSocket) {
        std::string dataStr(data, length);
        bool result = m_sslSocket->send(dataStr);
        if (!result) {
            m_lastError = m_sslSocket->getLastError();
        }
        return result;
    }
    
    // 明文模式：使用原有逻辑
    if (m_socket == INVALID_SOCKET_HANDLE) {
        setLastError("Socket句柄无效");
        return false;
    }
    
    std::cout << "[SocketClient] 发送数据 (" << length << " 字节)" << std::endl;
    
    size_t totalSent = 0;
    while (totalSent < length) {
        // 发送数据
#ifdef _WIN32
        int sent = ::send(m_socket, data + totalSent, 
                         static_cast<int>(length - totalSent), 0);
#else
        ssize_t sent = ::send(m_socket, data + totalSent, 
                             length - totalSent, 0);
#endif
        
        if (sent < 0) {
            int errorCode = SOCKET_ERROR_CODE;
            setLastError("发送数据失败: " + getSystemErrorMessage(errorCode));
            std::cerr << "[SocketClient] " << m_lastError << std::endl;
            m_connected = false;
            return false;
        }
        
        if (sent == 0) {
            setLastError("连接已被对方关闭");
            std::cerr << "[SocketClient] " << m_lastError << std::endl;
            m_connected = false;
            return false;
        }
        
        totalSent += sent;
    }
    
    std::cout << "[SocketClient] 数据发送成功 (" << totalSent << " 字节)" << std::endl;
    return true;
}

bool SocketClient::receive(std::string& buffer, size_t maxLength, int timeoutMs) {
    char* tempBuffer = new char[maxLength];
    size_t bytesReceived = 0;
    
    bool result = receive(tempBuffer, maxLength, bytesReceived, timeoutMs);
    
    if (result && bytesReceived > 0) {
        buffer.append(tempBuffer, bytesReceived);
    }
    
    delete[] tempBuffer;
    return result;
}

bool SocketClient::receive(char* buffer, size_t maxLength, 
                           size_t& bytesReceived, int timeoutMs) {
    bytesReceived = 0;
    
    if (!m_connected) {
        setLastError("未连接到服务器");
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (buffer == nullptr || maxLength == 0) {
        setLastError("接收缓冲区无效");
        return false;
    }
    
    // SSL模式：使用SSLSocket接收
    if (m_useSSL && m_sslSocket) {
        int received;
        if (timeoutMs > 0) {
            received = m_sslSocket->receiveWithTimeout(buffer, static_cast<int>(maxLength), 
                                                       timeoutMs / 1000);
        } else {
            received = m_sslSocket->receive(buffer, static_cast<int>(maxLength));
        }
        
        if (received > 0) {
            bytesReceived = static_cast<size_t>(received);
            std::cout << "[SocketClient] SSL接收到 " << bytesReceived << " 字节" << std::endl;
            return true;
        } else if (received == 0) {
            setLastError("连接已关闭");
            m_connected = false;
            return false;
        } else {
            m_lastError = m_sslSocket->getLastError();
            std::cerr << "[SocketClient] SSL接收失败: " << m_lastError << std::endl;
            return false;
        }
    }
    
    // 明文模式：使用原有逻辑
    if (m_socket == INVALID_SOCKET_HANDLE) {
        setLastError("Socket句柄无效");
        return false;
    }
    
    std::cout << "[SocketClient] 等待接收数据 (超时: " << timeoutMs << "ms)" << std::endl;
    
    // 设置超时
    if (timeoutMs > 0) {
        if (!setReceiveTimeout(timeoutMs)) {
            return false;
        }
    }
    
    // 使用select检查Socket可读性（支持超时）
    if (timeoutMs > 0) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(m_socket, &readSet);
        
        struct timeval timeout;
        timeout.tv_sec = timeoutMs / 1000;
        timeout.tv_usec = (timeoutMs % 1000) * 1000;
        
        int selectResult = select(
#ifdef _WIN32
            0, // Windows下此参数被忽略
#else
            m_socket + 1,
#endif
            &readSet, nullptr, nullptr, &timeout
        );
        
        if (selectResult < 0) {
            int errorCode = SOCKET_ERROR_CODE;
            setLastError("select()失败: " + getSystemErrorMessage(errorCode));
            std::cerr << "[SocketClient] " << m_lastError << std::endl;
            return false;
        }
        
        if (selectResult == 0) {
            setLastError("接收数据超时");
            std::cout << "[SocketClient] " << m_lastError << std::endl;
            return false;
        }
    }
    
    // 接收数据
#ifdef _WIN32
    int received = ::recv(m_socket, buffer, static_cast<int>(maxLength), 0);
#else
    ssize_t received = ::recv(m_socket, buffer, maxLength, 0);
#endif
    
    if (received < 0) {
        int errorCode = SOCKET_ERROR_CODE;
#ifdef _WIN32
        // Windows下超时错误
        if (errorCode == WSAETIMEDOUT) {
            setLastError("接收数据超时");
            std::cout << "[SocketClient] " << m_lastError << std::endl;
            return false;
        }
#else
        // Linux下超时错误
        if (errorCode == EAGAIN || errorCode == EWOULDBLOCK) {
            setLastError("接收数据超时");
            std::cout << "[SocketClient] " << m_lastError << std::endl;
            return false;
        }
#endif
        setLastError("接收数据失败: " + getSystemErrorMessage(errorCode));
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        m_connected = false;
        return false;
    }
    
    if (received == 0) {
        setLastError("连接已被对方关闭");
        std::cout << "[SocketClient] " << m_lastError << std::endl;
        m_connected = false;
        return false;
    }
    
    bytesReceived = static_cast<size_t>(received);
    std::cout << "[SocketClient] 接收到数据 (" << bytesReceived << " 字节)" << std::endl;
    
    return true;
}

void SocketClient::close() {
    // 如果是SSL连接，关闭SSL Socket（SSLSocket会处理底层socket）
    if (m_useSSL && m_sslSocket) {
        std::cout << "[SocketClient] 关闭SSL连接" << std::endl;
        m_sslSocket->close();
        // SSL Socket已经关闭了底层socket，标记为无效
        m_socket = INVALID_SOCKET_HANDLE;
    } else {
        // 关闭普通明文Socket
        if (m_socket != INVALID_SOCKET_HANDLE) {
            std::cout << "[SocketClient] 关闭Socket连接" << std::endl;
            
#ifdef _WIN32
            ::closesocket(m_socket);
#else
            ::close(m_socket);
#endif
            
            m_socket = INVALID_SOCKET_HANDLE;
        }
    }
    
    m_connected = false;
    m_useSSL = false;
}

bool SocketClient::isConnected() const {
    // 如果使用SSL，检查SSL Socket的连接状态
    if (m_useSSL && m_sslSocket) {
        return m_sslSocket->isConnected();
    }
    
    // 明文连接，检查普通Socket状态
    return m_connected && (m_socket != INVALID_SOCKET_HANDLE);
}

std::string SocketClient::getLastError() const {
    return m_lastError;
}

bool SocketClient::setSocketOptions(bool keepAlive, bool noDelay) {
    if (m_socket == INVALID_SOCKET_HANDLE) {
        setLastError("Socket未创建");
        return false;
    }
    
    std::cout << "[SocketClient] 设置Socket选项 (KeepAlive: " << keepAlive 
              << ", NoDelay: " << noDelay << ")" << std::endl;
    
    // 设置TCP Keep-Alive
    int keepAliveValue = keepAlive ? 1 : 0;
    if (setsockopt(m_socket, SOL_SOCKET, SO_KEEPALIVE, 
#ifdef _WIN32
                   reinterpret_cast<const char*>(&keepAliveValue),
#else
                   &keepAliveValue,
#endif
                   sizeof(keepAliveValue)) < 0) {
        int errorCode = SOCKET_ERROR_CODE;
        std::cerr << "[SocketClient] 设置SO_KEEPALIVE失败: " 
                  << getSystemErrorMessage(errorCode) << std::endl;
    }
    
    // 设置TCP_NODELAY（禁用Nagle算法）
    int noDelayValue = noDelay ? 1 : 0;
    if (setsockopt(m_socket, IPPROTO_TCP, TCP_NODELAY,
#ifdef _WIN32
                   reinterpret_cast<const char*>(&noDelayValue),
#else
                   &noDelayValue,
#endif
                   sizeof(noDelayValue)) < 0) {
        int errorCode = SOCKET_ERROR_CODE;
        std::cerr << "[SocketClient] 设置TCP_NODELAY失败: " 
                  << getSystemErrorMessage(errorCode) << std::endl;
    }
    
    return true;
}

// ============================================================================
// 私有辅助函数实现
// ============================================================================

#ifdef _WIN32
bool SocketClient::initializeWSA() {
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    
    if (result != 0) {
        setLastError("WSAStartup失败，错误码: " + std::to_string(result));
        return false;
    }
    
    m_wsaInitialized = true;
    return true;
}

void SocketClient::cleanupWSA() {
    if (m_wsaInitialized) {
        WSACleanup();
        m_wsaInitialized = false;
    }
}
#else
bool SocketClient::initializeWSA() {
    // Linux/macOS不需要初始化
    return true;
}

void SocketClient::cleanupWSA() {
    // Linux/macOS不需要清理
}
#endif

bool SocketClient::resolveHostname(const std::string& host, std::string& resolvedIP) {
    std::cout << "[SocketClient] 解析主机名: " << host << std::endl;
    
    // 检查是否已经是IP地址
    struct sockaddr_in sa;
    if (inet_pton(AF_INET, host.c_str(), &(sa.sin_addr)) == 1) {
        resolvedIP = host;
        std::cout << "[SocketClient] 输入已是IP地址: " << host << std::endl;
        return true;
    }
    
    // 使用getaddrinfo进行域名解析
    struct addrinfo hints, *result = nullptr;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;        // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    
    int ret = getaddrinfo(host.c_str(), nullptr, &hints, &result);
    if (ret != 0) {
#ifdef _WIN32
        setLastError("域名解析失败: " + std::string(gai_strerror(ret)));
#else
        setLastError("域名解析失败: " + std::string(gai_strerror(ret)));
#endif
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 获取第一个解析结果的IP地址
    if (result != nullptr) {
        struct sockaddr_in* addr = reinterpret_cast<struct sockaddr_in*>(result->ai_addr);
        char ipStr[INET_ADDRSTRLEN];
        
#ifdef _WIN32
        const char* ipResult = inet_ntop(AF_INET, &(addr->sin_addr), 
                                        ipStr, INET_ADDRSTRLEN);
#else
        const char* ipResult = inet_ntop(AF_INET, &(addr->sin_addr), 
                                        ipStr, INET_ADDRSTRLEN);
#endif
        
        if (ipResult != nullptr) {
            resolvedIP = ipStr;
            freeaddrinfo(result);
            return true;
        }
    }
    
    if (result != nullptr) {
        freeaddrinfo(result);
    }
    
    setLastError("无法获取IP地址");
    std::cerr << "[SocketClient] " << m_lastError << std::endl;
    return false;
}

bool SocketClient::setReceiveTimeout(int timeoutMs) {
    if (m_socket == INVALID_SOCKET_HANDLE) {
        return false;
    }
    
#ifdef _WIN32
    // Windows使用DWORD类型表示毫秒
    DWORD timeout = timeoutMs;
    if (setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, 
                   reinterpret_cast<const char*>(&timeout), 
                   sizeof(timeout)) < 0) {
        int errorCode = SOCKET_ERROR_CODE;
        setLastError("设置接收超时失败: " + getSystemErrorMessage(errorCode));
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
#else
    // Linux使用timeval结构
    struct timeval timeout;
    timeout.tv_sec = timeoutMs / 1000;
    timeout.tv_usec = (timeoutMs % 1000) * 1000;
    
    if (setsockopt(m_socket, SOL_SOCKET, SO_RCVTIMEO, 
                   &timeout, sizeof(timeout)) < 0) {
        int errorCode = SOCKET_ERROR_CODE;
        setLastError("设置接收超时失败: " + getSystemErrorMessage(errorCode));
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
#endif
    
    return true;
}

void SocketClient::setLastError(const std::string& errorMsg) {
    m_lastError = errorMsg;
}

std::string SocketClient::getSystemErrorMessage(int errorCode) const {
#ifdef _WIN32
    // Windows错误消息
    char* msgBuf = nullptr;
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | 
        FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        errorCode,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPSTR>(&msgBuf),
        0,
        nullptr
    );
    
    std::string message = msgBuf ? msgBuf : "未知错误";
    
    if (msgBuf) {
        LocalFree(msgBuf);
    }
    
    // 移除末尾的换行符
    while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
        message.pop_back();
    }
    
    return message + " (错误码: " + std::to_string(errorCode) + ")";
#else
    // Linux/macOS错误消息
    return std::string(strerror(errorCode)) + " (错误码: " + 
           std::to_string(errorCode) + ")";
#endif
}

// ============================================================================
// SSL支持方法
// ============================================================================

bool SocketClient::upgradeToSSL() {
    std::cout << "[SocketClient] 升级到SSL连接（STARTTLS）" << std::endl;
    
    if (!m_connected) {
        setLastError("未连接到服务器，无法升级为SSL");
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (m_useSSL) {
        std::cout << "[SocketClient] 已经是SSL连接，无需升级" << std::endl;
        return true;
    }
    
    if (m_socket == INVALID_SOCKET_HANDLE) {
        setLastError("Socket句柄无效");
        std::cerr << "[SocketClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 创建SSLSocket对象（如果还没有）
    if (!m_sslSocket) {
        m_sslSocket = new SSLSocket();
    }
    
    // 配置SSL选项
    m_sslSocket->setVerifyPeer(m_sslVerifyPeer);
    if (!m_sslCertFile.empty()) {
        m_sslSocket->setCertificateFile(m_sslCertFile);
    }
    
    // 将现有socket转移给SSLSocket并升级为SSL
    std::cout << "[SocketClient] 将socket转移给SSLSocket进行升级" << std::endl;
    
    // 将socket句柄转移给SSLSocket
    if (!m_sslSocket->attachAndUpgradeSocket(m_socket, m_host)) {
        m_lastError = m_sslSocket->getLastError();
        std::cerr << "[SocketClient] SSL升级失败: " << m_lastError << std::endl;
        return false;
    }
    
    // 升级成功，标记为SSL模式
    m_useSSL = true;
    
    // 注意：socket句柄已经转移给SSLSocket，这里不再直接使用m_socket
    // 但为了兼容性，保留句柄值（由SSLSocket管理）
    
    std::cout << "[SocketClient] STARTTLS升级成功！" << std::endl;
    return true;
}

void SocketClient::setSSLVerifyPeer(bool verify) {
    m_sslVerifyPeer = verify;
    std::cout << "[SocketClient] SSL证书验证: " << (verify ? "启用" : "禁用") << std::endl;
    
    // 如果SSL Socket已创建，立即应用设置
    if (m_sslSocket) {
        m_sslSocket->setVerifyPeer(verify);
    }
}

void SocketClient::setSSLCertificateFile(const std::string& certFile) {
    m_sslCertFile = certFile;
    std::cout << "[SocketClient] SSL证书文件: " << certFile << std::endl;
    
    // 如果SSL Socket已创建，立即应用设置
    if (m_sslSocket) {
        m_sslSocket->setCertificateFile(certFile);
    }
}

bool SocketClient::isSSLEnabled() const {
    return m_useSSL;
}

} // namespace Socket
} // namespace Core
} // namespace EmailClient

