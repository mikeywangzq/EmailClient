/**
 * @file SMTPClient.cpp
 * @brief SMTP协议客户端实现
 * @author mikey
 * @date 2025-12-08
 */

#include "SMTPClient.h"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace EmailClient {
namespace Core {
namespace Protocol {

using namespace Socket;
using namespace Utils;

// ============================================================================
// 构造函数和析构函数
// ============================================================================

SMTPClient::SMTPClient()
    : m_socket(nullptr)
    , m_server("")
    , m_port(587)
    , m_username("")
    , m_password("")
    , m_authenticated(false)
    , m_lastError("")
    , m_from("")
    , m_subject("")
    , m_content("")
{
    // 创建Socket客户端对象
    m_socket = new SocketClient();
    std::cout << "[SMTPClient] SMTP客户端已创建" << std::endl;
}

SMTPClient::~SMTPClient() {
    std::cout << "[SMTPClient] 销毁SMTP客户端" << std::endl;
    
    // 断开连接
    disconnect();
    
    // 释放Socket对象
    if (m_socket != nullptr) {
        delete m_socket;
        m_socket = nullptr;
    }
}

// ============================================================================
// 连接管理
// ============================================================================

bool SMTPClient::connect(const std::string& server, int port) {
    std::cout << "[SMTPClient] 连接到SMTP服务器: " << server << ":" << port << std::endl;
    
    // 参数验证
    if (server.empty()) {
        setLastError("服务器地址不能为空");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (port <= 0 || port > 65535) {
        setLastError("端口号无效: " + std::to_string(port));
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 保存连接参数
    m_server = server;
    m_port = port;
    
    // 判断SSL模式
    bool useSSL = (port == 465);          // 465端口：直接SSL连接
    bool useSTARTTLS = (port == 587);     // 587端口：STARTTLS升级
    
    if (useSSL) {
        std::cout << "[SMTPClient] 使用直接SSL连接模式（端口465）" << std::endl;
        m_socket->setSSLVerifyPeer(false);  // 默认不验证证书（可配置）
    } else if (useSTARTTLS) {
        std::cout << "[SMTPClient] 使用STARTTLS升级模式（端口587）" << std::endl;
    } else {
        std::cout << "[SMTPClient] 使用明文连接模式（端口" << port << "）" << std::endl;
    }
    
    // 使用Socket连接服务器
    if (!m_socket->connect(server, port, useSSL)) {
        setLastError("Socket连接失败: " + m_socket->getLastError());
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[SMTPClient] Socket连接成功，等待服务器欢迎消息..." << std::endl;
    
    // 读取服务器的欢迎消息（220响应码）
    std::string response = readResponse();
    if (response.empty()) {
        setLastError("未收到服务器欢迎消息");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        m_socket->close();
        return false;
    }
    
    std::cout << "[SMTPClient] 服务器响应: " << response << std::endl;
    
    // 验证响应码是否为220（服务就绪）
    int code = parseResponseCode(response);
    if (code != 220) {
        setLastError("服务器欢迎消息错误，期望220但收到" + std::to_string(code));
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        m_socket->close();
        return false;
    }
    
    // 发送EHLO握手
    if (!sendEHLO()) {
        std::cerr << "[SMTPClient] EHLO握手失败" << std::endl;
        m_socket->close();
        return false;
    }
    
    // 如果是587端口，执行STARTTLS升级
    if (useSTARTTLS) {
        std::cout << "[SMTPClient] 开始STARTTLS升级..." << std::endl;
        
        // 发送STARTTLS命令
        if (!sendCommand("STARTTLS", 220)) {
            setLastError("STARTTLS命令失败");
            std::cerr << "[SMTPClient] " << m_lastError << std::endl;
            m_socket->close();
            return false;
        }
        
        std::cout << "[SMTPClient] 服务器准备就绪，升级到SSL..." << std::endl;
        
        // 升级为SSL连接
        m_socket->setSSLVerifyPeer(false);  // 默认不验证证书（可配置）
        if (!m_socket->upgradeToSSL()) {
            setLastError("SSL升级失败: " + m_socket->getLastError());
            std::cerr << "[SMTPClient] " << m_lastError << std::endl;
            m_socket->close();
            return false;
        }
        
        std::cout << "[SMTPClient] SSL升级成功" << std::endl;
        
        // SSL升级后需要重新发送EHLO
        std::cout << "[SMTPClient] SSL连接后重新发送EHLO..." << std::endl;
        if (!sendEHLO()) {
            std::cerr << "[SMTPClient] SSL连接后EHLO握手失败" << std::endl;
            m_socket->close();
            return false;
        }
    }
    
    std::cout << "[SMTPClient] 连接建立成功" << std::endl;
    return true;
}

void SMTPClient::disconnect() {
    if (!isConnected()) {
        return;
    }
    
    std::cout << "[SMTPClient] 断开SMTP连接" << std::endl;
    
    // 发送QUIT命令
    try {
        std::string quitCommand = "QUIT\r\n";
        if (m_socket->send(quitCommand)) {
            // 读取服务器的221响应（可选）
            std::string response = readResponse();
            std::cout << "[SMTPClient] 服务器响应: " << response << std::endl;
        }
    } catch (...) {
        // 忽略QUIT命令的错误
    }
    
    // 关闭Socket连接
    m_socket->close();
    
    // 重置认证状态
    m_authenticated = false;
    
    std::cout << "[SMTPClient] 连接已断开" << std::endl;
}

bool SMTPClient::isConnected() const {
    return (m_socket != nullptr && m_socket->isConnected());
}

// ============================================================================
// 邮件信息设置
// ============================================================================

void SMTPClient::setFrom(const std::string& from) {
    m_from = from;
    std::cout << "[SMTPClient] 设置发件人: " << from << std::endl;
}

void SMTPClient::addRecipient(const std::string& to) {
    if (!to.empty() && validateEmail(to)) {
        m_recipients.push_back(to);
        std::cout << "[SMTPClient] 添加收件人: " << to << std::endl;
    } else {
        std::cerr << "[SMTPClient] 无效的收件人邮箱: " << to << std::endl;
    }
}

void SMTPClient::addCc(const std::string& cc) {
    if (!cc.empty() && validateEmail(cc)) {
        m_ccList.push_back(cc);
        std::cout << "[SMTPClient] 添加抄送: " << cc << std::endl;
    } else {
        std::cerr << "[SMTPClient] 无效的抄送邮箱: " << cc << std::endl;
    }
}

void SMTPClient::addBcc(const std::string& bcc) {
    if (!bcc.empty() && validateEmail(bcc)) {
        m_bccList.push_back(bcc);
        std::cout << "[SMTPClient] 添加密送: " << bcc << std::endl;
    } else {
        std::cerr << "[SMTPClient] 无效的密送邮箱: " << bcc << std::endl;
    }
}

void SMTPClient::setSubject(const std::string& subject) {
    m_subject = subject;
    std::cout << "[SMTPClient] 设置主题: " << subject << std::endl;
}

void SMTPClient::setContent(const std::string& content) {
    m_content = content;
    std::cout << "[SMTPClient] 设置正文 (" << content.length() << " 字节)" << std::endl;
}

void SMTPClient::clearRecipients() {
    m_recipients.clear();
    m_ccList.clear();
    m_bccList.clear();
    std::cout << "[SMTPClient] 清除所有收件人" << std::endl;
}

void SMTPClient::clearMessage() {
    m_from.clear();
    m_recipients.clear();
    m_ccList.clear();
    m_bccList.clear();
    m_subject.clear();
    m_content.clear();
    std::cout << "[SMTPClient] 清除邮件内容" << std::endl;
}

std::string SMTPClient::getLastError() const {
    return m_lastError;
}

// ============================================================================
// SMTP命令发送和响应处理
// ============================================================================

bool SMTPClient::sendCommand(const std::string& command, int expectedCode) {
    std::vector<int> codes = {expectedCode};
    return sendCommand(command, codes);
}

bool SMTPClient::sendCommand(const std::string& command, 
                             const std::vector<int>& expectedCodes) {
    if (!isConnected()) {
        setLastError("未连接到服务器");
        return false;
    }
    
    // 添加CRLF结束符
    std::string fullCommand = command + "\r\n";
    
    std::cout << "[SMTPClient] 发送命令: " << command << std::endl;
    
    // 通过Socket发送命令
    if (!m_socket->send(fullCommand)) {
        setLastError("发送命令失败: " + command + " - " + m_socket->getLastError());
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 读取服务器响应
    std::string response = readResponse();
    if (response.empty()) {
        setLastError("未收到服务器响应");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[SMTPClient] 服务器响应: " << response << std::endl;
    
    // 解析响应码
    int code = parseResponseCode(response);
    
    // 验证响应码是否在期望列表中
    bool codeMatched = false;
    for (int expectedCode : expectedCodes) {
        if (code == expectedCode) {
            codeMatched = true;
            break;
        }
    }
    
    if (!codeMatched) {
        std::ostringstream oss;
        oss << "命令 '" << command << "' 失败，期望响应码 ";
        for (size_t i = 0; i < expectedCodes.size(); ++i) {
            oss << expectedCodes[i];
            if (i < expectedCodes.size() - 1) {
                oss << "/";
            }
        }
        oss << " 但收到 " << code << ": " << response;
        setLastError(oss.str());
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    return true;
}

std::string SMTPClient::readResponse() {
    if (!isConnected()) {
        return "";
    }
    
    std::string fullResponse;
    bool multiLine = false;
    
    do {
        // 接收一行数据
        std::string buffer;
        if (!m_socket->receive(buffer, 1024, 10000)) {  // 10秒超时
            std::cerr << "[SMTPClient] 接收响应失败: " 
                      << m_socket->getLastError() << std::endl;
            break;
        }
        
        fullResponse += buffer;
        
        // 检查是否是多行响应
        // 多行响应格式：250-First line\r\n250-Second line\r\n250 Last line\r\n
        // 单行响应格式：250 OK\r\n
        if (fullResponse.length() >= 4) {
            // 查找最后一个完整的响应行
            size_t lastCRLF = fullResponse.rfind("\r\n");
            if (lastCRLF != std::string::npos && lastCRLF >= 3) {
                // 检查倒数第二行的第4个字符
                // 如果是'-'则表示还有后续行，如果是' '则表示最后一行
                size_t lineStart = fullResponse.rfind("\r\n", lastCRLF - 1);
                if (lineStart == std::string::npos) {
                    lineStart = 0;
                } else {
                    lineStart += 2;  // 跳过\r\n
                }
                
                if (lineStart + 3 < fullResponse.length()) {
                    char separator = fullResponse[lineStart + 3];
                    multiLine = (separator == '-');
                    
                    // 如果不是多行（separator是空格），则完成接收
                    if (!multiLine) {
                        break;
                    }
                }
            }
        }
        
    } while (multiLine || fullResponse.find("\r\n") == std::string::npos);
    
    return fullResponse;
}

int SMTPClient::parseResponseCode(const std::string& response) {
    if (response.length() < 3) {
        return -1;
    }
    
    // SMTP响应格式：[3位数字][空格或-][消息]\r\n
    // 例如：250 OK 或 250-First line
    std::string codeStr = response.substr(0, 3);
    
    // 验证前3个字符是否都是数字
    for (char c : codeStr) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return -1;
        }
    }
    
    // 转换为整数
    try {
        return std::stoi(codeStr);
    } catch (...) {
        return -1;
    }
}

// ============================================================================
// 认证功能
// ============================================================================

bool SMTPClient::login(const std::string& username, const std::string& password) {
    std::cout << "[SMTPClient] 开始登录认证" << std::endl;
    std::cout << "[SMTPClient] 用户名: " << username << std::endl;
    
    // 参数验证
    if (username.empty() || password.empty()) {
        setLastError("用户名或密码不能为空");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (!isConnected()) {
        setLastError("未连接到服务器");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 保存认证信息
    m_username = username;
    m_password = password;
    
    // 发送认证
    if (!sendAUTH()) {
        std::cerr << "[SMTPClient] 认证失败" << std::endl;
        return false;
    }
    
    // 设置认证状态
    m_authenticated = true;
    std::cout << "[SMTPClient] 登录成功" << std::endl;
    
    return true;
}

// ============================================================================
// 邮件发送
// ============================================================================

bool SMTPClient::sendMail() {
    std::cout << "[SMTPClient] 开始发送邮件" << std::endl;
    
    // 步骤1: 检查连接和认证状态
    if (!isConnected()) {
        setLastError("未连接到服务器");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (!m_authenticated) {
        setLastError("未认证，请先调用login()");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 步骤2: 验证邮件信息完整性
    if (m_from.empty()) {
        setLastError("未设置发件人，请调用setFrom()");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (m_recipients.empty()) {
        setLastError("未设置收件人，请调用addRecipient()");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    if (m_subject.empty()) {
        std::cout << "[SMTPClient] 警告: 邮件主题为空" << std::endl;
    }
    
    if (m_content.empty()) {
        std::cout << "[SMTPClient] 警告: 邮件正文为空" << std::endl;
    }
    
    // 步骤3: 执行SMTP发送流程
    std::cout << "[SMTPClient] 发件人: " << m_from << std::endl;
    std::cout << "[SMTPClient] 收件人数量: " << m_recipients.size() << std::endl;
    std::cout << "[SMTPClient] 抄送数量: " << m_ccList.size() << std::endl;
    std::cout << "[SMTPClient] 密送数量: " << m_bccList.size() << std::endl;
    
    // 发送MAIL FROM
    if (!sendMAILFROM()) {
        std::cerr << "[SMTPClient] MAIL FROM 失败" << std::endl;
        return false;
    }
    
    // 发送RCPT TO
    if (!sendRCPTTO()) {
        std::cerr << "[SMTPClient] RCPT TO 失败" << std::endl;
        return false;
    }
    
    // 发送DATA和邮件内容
    if (!sendDATA()) {
        std::cerr << "[SMTPClient] DATA 失败" << std::endl;
        return false;
    }
    
    std::cout << "[SMTPClient] 邮件发送成功！" << std::endl;
    return true;
}

// ============================================================================
// SMTP协议步骤方法
// ============================================================================

bool SMTPClient::sendEHLO() {
    std::cout << "[SMTPClient] 发送EHLO握手" << std::endl;
    
    // EHLO命令需要提供客户端标识
    // 这里使用"client"作为标识，也可以使用本机名或域名
    std::string ehloCommand = "EHLO client";
    
    // EHLO可能返回250（成功）
    // 注意：EHLO通常返回多行响应，包含服务器支持的功能列表
    // 例如：
    // 250-smtp.qq.com
    // 250-PIPELINING
    // 250-SIZE 73400320
    // 250-AUTH LOGIN PLAIN
    // 250 8BITMIME
    return sendCommand(ehloCommand, 250);
}

bool SMTPClient::sendAUTH() {
    std::cout << "[SMTPClient] 开始AUTH LOGIN认证流程" << std::endl;
    
    // 步骤1: 发送 AUTH LOGIN 命令
    // 服务器应该返回334响应码，表示准备接收用户名
    std::cout << "[SMTPClient] 发送AUTH LOGIN" << std::endl;
    if (!sendCommand("AUTH LOGIN", 334)) {
        setLastError("AUTH LOGIN命令失败");
        return false;
    }
    
    // 步骤2: 发送Base64编码的用户名
    std::string encodedUsername = Base64::encodeString(m_username);
    std::cout << "[SMTPClient] 发送Base64编码的用户名" << std::endl;
    std::cout << "[SMTPClient] 编码后: " << encodedUsername << std::endl;
    
    if (!sendCommand(encodedUsername, 334)) {
        setLastError("用户名认证失败");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    // 步骤3: 发送Base64编码的密码
    std::string encodedPassword = Base64::encodeString(m_password);
    std::cout << "[SMTPClient] 发送Base64编码的密码" << std::endl;
    std::cout << "[SMTPClient] 编码后: " << encodedPassword << std::endl;
    
    // 235表示认证成功
    if (!sendCommand(encodedPassword, 235)) {
        setLastError("密码认证失败，请检查密码或授权码是否正确");
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[SMTPClient] AUTH LOGIN认证成功" << std::endl;
    return true;
}

bool SMTPClient::sendMAILFROM() {
    std::cout << "[SMTPClient] 发送MAIL FROM命令" << std::endl;
    
    // MAIL FROM命令格式：MAIL FROM:<sender@example.com>
    std::string command = "MAIL FROM:<" + m_from + ">";
    
    // 服务器应该返回250响应码
    if (!sendCommand(command, 250)) {
        setLastError("MAIL FROM命令失败");
        return false;
    }
    
    return true;
}

bool SMTPClient::sendRCPTTO() {
    std::cout << "[SMTPClient] 发送RCPT TO命令" << std::endl;
    
    int totalRecipients = 0;
    
    // 处理普通收件人列表
    for (const auto& recipient : m_recipients) {
        std::string command = "RCPT TO:<" + recipient + ">";
        std::cout << "[SMTPClient] 添加收件人: " << recipient << std::endl;
        
        if (!sendCommand(command, 250)) {
            setLastError("添加收件人失败: " + recipient);
            std::cerr << "[SMTPClient] " << m_lastError << std::endl;
            return false;
        }
        totalRecipients++;
    }
    
    // 处理抄送列表
    for (const auto& cc : m_ccList) {
        std::string command = "RCPT TO:<" + cc + ">";
        std::cout << "[SMTPClient] 添加抄送: " << cc << std::endl;
        
        if (!sendCommand(command, 250)) {
            setLastError("添加抄送失败: " + cc);
            std::cerr << "[SMTPClient] " << m_lastError << std::endl;
            return false;
        }
        totalRecipients++;
    }
    
    // 处理密送列表
    for (const auto& bcc : m_bccList) {
        std::string command = "RCPT TO:<" + bcc + ">";
        std::cout << "[SMTPClient] 添加密送: " << bcc << std::endl;
        
        if (!sendCommand(command, 250)) {
            setLastError("添加密送失败: " + bcc);
            std::cerr << "[SMTPClient] " << m_lastError << std::endl;
            return false;
        }
        totalRecipients++;
    }
    
    std::cout << "[SMTPClient] 成功添加 " << totalRecipients << " 个收件人" << std::endl;
    return true;
}

bool SMTPClient::sendDATA() {
    std::cout << "[SMTPClient] 发送DATA命令" << std::endl;
    
    // 步骤1: 发送DATA命令
    // 服务器应该返回354响应码，表示准备接收邮件内容
    if (!sendCommand("DATA", 354)) {
        setLastError("DATA命令失败");
        return false;
    }
    
    std::cout << "[SMTPClient] 服务器准备接收邮件内容" << std::endl;
    
    // 步骤2: 构建邮件内容（包括邮件头和正文）
    std::string mailContent = buildMailContent();
    
    std::cout << "[SMTPClient] 邮件内容大小: " << mailContent.length() 
              << " 字节" << std::endl;
    
    // 步骤3: 发送邮件内容
    // 注意：这里直接发送，不等待响应
    if (!m_socket->send(mailContent)) {
        setLastError("发送邮件内容失败: " + m_socket->getLastError());
        std::cerr << "[SMTPClient] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[SMTPClient] 邮件内容发送完成" << std::endl;
    
    // 步骤4: 发送结束标记
    // 单独一行的点号 "." 表示邮件内容结束
    // 注意：这里使用sendCommand会自动添加\r\n
    std::cout << "[SMTPClient] 发送邮件结束标记(.)" << std::endl;
    
    if (!sendCommand(".", 250)) {
        setLastError("发送邮件结束标记失败");
        return false;
    }
    
    std::cout << "[SMTPClient] 邮件数据发送成功" << std::endl;
    return true;
}

// ============================================================================
// 辅助方法
// ============================================================================

std::string SMTPClient::buildMailContent() {
    std::cout << "[SMTPClient] 构建邮件内容" << std::endl;
    
    std::ostringstream ss;
    
    // ========================================================================
    // 邮件头部分
    // ========================================================================
    
    // From: 发件人
    ss << "From: " << m_from << "\r\n";
    
    // To: 收件人列表
    if (!m_recipients.empty()) {
        ss << "To: ";
        for (size_t i = 0; i < m_recipients.size(); ++i) {
            ss << m_recipients[i];
            if (i < m_recipients.size() - 1) {
                ss << ", ";
            }
        }
        ss << "\r\n";
    }
    
    // Cc: 抄送列表（可选）
    if (!m_ccList.empty()) {
        ss << "Cc: ";
        for (size_t i = 0; i < m_ccList.size(); ++i) {
            ss << m_ccList[i];
            if (i < m_ccList.size() - 1) {
                ss << ", ";
            }
        }
        ss << "\r\n";
    }
    
    // 注意：Bcc（密送）不应该出现在邮件头中
    // 密送收件人对其他收件人不可见
    
    // Subject: 主题
    // 注意：如果主题包含中文，可能需要使用MIME编码
    // 这里简化处理，直接使用UTF-8
    ss << "Subject: " << m_subject << "\r\n";
    
    // MIME-Version: MIME版本
    ss << "MIME-Version: 1.0\r\n";
    
    // Content-Type: 内容类型
    // 这里使用纯文本格式，字符集为UTF-8
    ss << "Content-Type: text/plain; charset=UTF-8\r\n";
    
    // Content-Transfer-Encoding: 传输编码
    ss << "Content-Transfer-Encoding: 8bit\r\n";
    
    // Date: 发送日期（可选，服务器通常会自动添加）
    // 这里可以添加当前时间，格式如：Date: Mon, 8 Dec 2025 10:00:00 +0800
    
    // ========================================================================
    // 空行分隔邮件头和正文
    // ========================================================================
    ss << "\r\n";
    
    // ========================================================================
    // 邮件正文部分
    // ========================================================================
    ss << m_content;
    
    // 确保正文以\r\n结尾
    if (!m_content.empty()) {
        size_t len = m_content.length();
        if (len < 2 || m_content[len-2] != '\r' || m_content[len-1] != '\n') {
            ss << "\r\n";
        }
    }
    
    std::string mailContent = ss.str();
    
    std::cout << "[SMTPClient] 邮件内容构建完成" << std::endl;
    std::cout << "[SMTPClient] 邮件头 + 正文总大小: " 
              << mailContent.length() << " 字节" << std::endl;
    
    return mailContent;
}

bool SMTPClient::validateEmail(const std::string& email) {
    // 基本验证：检查是否包含@符号
    if (email.empty()) {
        return false;
    }
    
    // 查找@符号
    size_t atPos = email.find('@');
    if (atPos == std::string::npos || atPos == 0 || atPos == email.length() - 1) {
        return false;
    }
    
    // 检查@符号后是否有域名部分
    std::string domain = email.substr(atPos + 1);
    if (domain.find('.') == std::string::npos) {
        return false;
    }
    
    // 检查是否只有一个@符号
    if (email.find('@', atPos + 1) != std::string::npos) {
        return false;
    }
    
    // 简单验证通过
    return true;
}

void SMTPClient::setLastError(const std::string& error) {
    m_lastError = error;
}

} // namespace Protocol
} // namespace Core
} // namespace EmailClient

