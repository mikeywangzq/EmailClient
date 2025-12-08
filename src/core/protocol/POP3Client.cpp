/**
 * @file POP3Client.cpp
 * @brief POP3协议客户端实现
 * @author mikey
 * @date 2025-12-08
 */

#include "POP3Client.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace EmailClient {
namespace Core {
namespace Protocol {

using namespace Socket;

// ============================================================================
// 构造函数和析构函数
// ============================================================================

POP3Client::POP3Client()
    : m_socket(nullptr)
    , m_server("")
    , m_port(110)
    , m_username("")
    , m_authenticated(false)
    , m_lastError("")
{
    // 创建Socket客户端对象
    m_socket = new SocketClient();
    std::cout << "[POP3Client] POP3客户端已创建" << std::endl;
}

POP3Client::~POP3Client() {
    std::cout << "[POP3Client] 销毁POP3客户端" << std::endl;
    
    // 如果还连接着，先断开连接
    if (isConnected()) {
        disconnect();
    }
    
    // 释放Socket对象
    if (m_socket != nullptr) {
        delete m_socket;
        m_socket = nullptr;
    }
}

// ============================================================================
// 连接管理
// ============================================================================

bool POP3Client::connect(const std::string& server, int port) {
    std::cout << "[POP3Client] 连接到POP3服务器: " << server << ":" << port << std::endl;
    
    // 参数验证
    if (server.empty()) {
        setLastError("服务器地址不能为空");
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    if (port <= 0 || port > 65535) {
        setLastError("端口号无效: " + std::to_string(port));
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    // 保存连接参数
    m_server = server;
    m_port = port;
    
    // 步骤1: 使用Socket连接服务器
    if (!m_socket->connect(server, port)) {
        setLastError("无法连接到服务器: " + server + " - " + m_socket->getLastError());
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[POP3Client] Socket连接成功，等待服务器欢迎消息..." << std::endl;
    
    // 步骤2: 读取服务器的欢迎消息
    // POP3服务器连接成功后会发送 +OK 欢迎消息
    std::string response = readResponse();
    if (response.empty()) {
        setLastError("未收到服务器欢迎消息");
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        m_socket->close();
        return false;
    }
    
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    // 步骤3: 验证响应是否为正响应（+OK）
    if (!isPositiveResponse(response)) {
        setLastError("服务器响应错误: " + response);
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        m_socket->close();
        return false;
    }
    
    std::cout << "[POP3Client] 连接建立成功" << std::endl;
    return true;
}

void POP3Client::disconnect() {
    if (!isConnected()) {
        return;
    }
    
    std::cout << "[POP3Client] 断开POP3连接" << std::endl;
    
    // 发送QUIT命令
    // 注意：QUIT命令会触发服务器执行所有标记为删除的邮件的实际删除操作
    sendQUIT();
    
    // 关闭Socket连接
    m_socket->close();
    
    // 重置认证状态
    m_authenticated = false;
    
    std::cout << "[POP3Client] 连接已断开" << std::endl;
}

bool POP3Client::isConnected() const {
    return (m_socket != nullptr && m_socket->isConnected());
}

// ============================================================================
// 认证功能
// ============================================================================

bool POP3Client::login(const std::string& username, const std::string& password) {
    std::cout << "[POP3Client] 开始登录认证" << std::endl;
    std::cout << "[POP3Client] 用户名: " << username << std::endl;
    
    // 参数验证
    if (username.empty() || password.empty()) {
        setLastError("用户名或密码不能为空");
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    if (!isConnected()) {
        setLastError("未连接到服务器");
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    // 保存用户名
    m_username = username;
    
    // 步骤1: 发送USER命令
    if (!sendUSER(username)) {
        std::cerr << "[POP3Client] USER命令失败" << std::endl;
        return false;
    }
    
    // 步骤2: 发送PASS命令
    if (!sendPASS(password)) {
        std::cerr << "[POP3Client] PASS命令失败" << std::endl;
        return false;
    }
    
    // 设置认证状态
    m_authenticated = true;
    std::cout << "[POP3Client] 登录成功" << std::endl;
    
    return true;
}

// ============================================================================
// 邮件统计和查询
// ============================================================================

bool POP3Client::getMailCount(int& mailCount, size_t& totalSize) {
    std::cout << "[POP3Client] 获取邮件统计信息" << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    return sendSTAT(mailCount, totalSize);
}

bool POP3Client::listMails(std::vector<MailInfo>& mailList) {
    std::cout << "[POP3Client] 列出所有邮件" << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    return sendLIST(mailList);
}

bool POP3Client::getMailInfo(int mailId, MailInfo& info) {
    std::cout << "[POP3Client] 获取邮件信息: #" << mailId << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    if (mailId <= 0) {
        setLastError("无效的邮件编号");
        return false;
    }
    
    // 发送 LIST mailId 命令
    std::string command = "LIST " + std::to_string(mailId);
    if (!sendCommand(command)) {
        return false;
    }
    
    std::string response = readResponse();
    if (!isPositiveResponse(response)) {
        setLastError("获取邮件信息失败: " + response);
        return false;
    }
    
    // 解析响应：+OK mailId size
    std::istringstream iss(response);
    std::string ok;
    int id;
    size_t size;
    
    iss >> ok >> id >> size;
    
    info.id = id;
    info.size = size;
    info.deleted = false;
    
    return true;
}

// ============================================================================
// 邮件内容获取
// ============================================================================

bool POP3Client::retrieveMail(int mailId, MailContent& mail) {
    std::cout << "[POP3Client] 获取邮件内容: #" << mailId << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    if (mailId <= 0) {
        setLastError("无效的邮件编号");
        return false;
    }
    
    std::string content;
    if (!sendRETR(mailId, content)) {
        return false;
    }
    
    // 解析邮件内容
    mail.id = mailId;
    mail.rawContent = content;
    parseMailContent(content, mail);
    
    std::cout << "[POP3Client] 邮件获取成功" << std::endl;
    return true;
}

bool POP3Client::retrieveMailTop(int mailId, int lines, std::string& header) {
    std::cout << "[POP3Client] 获取邮件头: #" << mailId << " (前" << lines << "行)" << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    if (mailId <= 0) {
        setLastError("无效的邮件编号");
        return false;
    }
    
    return sendTOP(mailId, lines, header);
}

// ============================================================================
// 邮件管理
// ============================================================================

bool POP3Client::deleteMail(int mailId) {
    std::cout << "[POP3Client] 标记删除邮件: #" << mailId << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    if (mailId <= 0) {
        setLastError("无效的邮件编号");
        return false;
    }
    
    return sendDELE(mailId);
}

bool POP3Client::resetDelete() {
    std::cout << "[POP3Client] 取消所有删除标记" << std::endl;
    
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    return sendRSET();
}

// ============================================================================
// 辅助功能
// ============================================================================

bool POP3Client::noop() {
    if (!isConnected() || !m_authenticated) {
        setLastError("未连接或未认证");
        return false;
    }
    
    if (!sendCommand("NOOP")) {
        return false;
    }
    
    std::string response = readResponse();
    return isPositiveResponse(response);
}

std::string POP3Client::getLastError() const {
    return m_lastError;
}

// ============================================================================
// POP3命令发送和响应处理
// ============================================================================

bool POP3Client::sendCommand(const std::string& command) {
    if (!isConnected()) {
        setLastError("未连接到服务器");
        return false;
    }
    
    // 添加CRLF结束符
    std::string fullCommand = command + "\r\n";
    
    std::cout << "[POP3Client] 发送命令: " << command << std::endl;
    
    // 通过Socket发送命令
    if (!m_socket->send(fullCommand)) {
        setLastError("发送命令失败: " + command + " - " + m_socket->getLastError());
        std::cerr << "[POP3Client] " << m_lastError << std::endl;
        return false;
    }
    
    return true;
}

std::string POP3Client::readResponse() {
    if (!isConnected()) {
        return "";
    }
    
    // 读取单行响应（以\r\n结束）
    std::string response;
    
    // 使用较大的缓冲区
    if (!m_socket->receive(response, 2048, 10000)) {  // 10秒超时
        std::cerr << "[POP3Client] 接收响应失败: " 
                  << m_socket->getLastError() << std::endl;
        return "";
    }
    
    // 移除末尾的\r\n
    size_t pos = response.find("\r\n");
    if (pos != std::string::npos) {
        response = response.substr(0, pos);
    }
    
    return response;
}

std::string POP3Client::readMultilineResponse() {
    if (!isConnected()) {
        return "";
    }
    
    // POP3多行响应格式：
    // +OK
    // line1
    // line2
    // ...
    // .
    // 
    // 响应以单独一行的"."结束
    
    std::string result;
    bool foundEnd = false;
    
    std::cout << "[POP3Client] 读取多行响应..." << std::endl;
    
    while (!foundEnd) {
        std::string chunk;
        
        // 接收数据
        if (!m_socket->receive(chunk, 4096, 10000)) {  // 10秒超时
            std::cerr << "[POP3Client] 接收多行响应失败" << std::endl;
            break;
        }
        
        result += chunk;
        
        // 检查是否包含结束标记 \r\n.\r\n
        if (result.find("\r\n.\r\n") != std::string::npos) {
            foundEnd = true;
        }
    }
    
    // 移除结束标记
    size_t endPos = result.find("\r\n.\r\n");
    if (endPos != std::string::npos) {
        result = result.substr(0, endPos);
    }
    
    std::cout << "[POP3Client] 多行响应接收完成 (" << result.length() << " 字节)" << std::endl;
    
    return result;
}

bool POP3Client::isPositiveResponse(const std::string& response) {
    // POP3成功响应以+OK开头
    // 失败响应以-ERR开头
    return (response.length() >= 3 && response.substr(0, 3) == "+OK");
}

// ============================================================================
// POP3协议命令实现
// ============================================================================

bool POP3Client::sendUSER(const std::string& username) {
    std::cout << "[POP3Client] 发送USER命令" << std::endl;
    
    std::string command = "USER " + username;
    if (!sendCommand(command)) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("USER命令失败: " + response);
        return false;
    }
    
    return true;
}

bool POP3Client::sendPASS(const std::string& password) {
    std::cout << "[POP3Client] 发送PASS命令" << std::endl;
    
    std::string command = "PASS " + password;
    if (!sendCommand(command)) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("密码认证失败: " + response);
        return false;
    }
    
    return true;
}

bool POP3Client::sendQUIT() {
    std::cout << "[POP3Client] 发送QUIT命令" << std::endl;
    
    if (!sendCommand("QUIT")) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    return isPositiveResponse(response);
}

// ============================================================================
// 辅助方法
// ============================================================================

void POP3Client::setLastError(const std::string& error) {
    m_lastError = error;
}

} // namespace Protocol
} // namespace Core
} // namespace EmailClient

