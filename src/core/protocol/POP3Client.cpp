/**
 * @file POP3Client.cpp
 * @brief POP3协议客户端实现
 * @author mikey
 * @date 2025-12-08
 */

#include "POP3Client.h"
#include "core/utils/Base64.h"
#include "core/utils/MIMEParser.h"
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
    
    // 判断SSL模式
    bool useSSL = (port == 995);  // 995端口：直接SSL连接（POP3S）
    
    if (useSSL) {
        std::cout << "[POP3Client] 使用SSL连接模式（端口995）" << std::endl;
        m_socket->setSSLVerifyPeer(false);  // 默认不验证证书（可配置）
    } else {
        std::cout << "[POP3Client] 使用明文连接模式（端口" << port << "）" << std::endl;
    }
    
    // 步骤1: 使用Socket连接服务器
    if (!m_socket->connect(server, port, useSSL)) {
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
    
    // 获取邮件原始内容
    std::string rawContent;
    if (!sendRETR(mailId, rawContent)) {
        return false;
    }
    
    mail.id = mailId;
    mail.rawContent = rawContent;
    
    // 尝试使用MIME解析器进行高级解析
    std::cout << "[POP3Client] 使用MIME解析器解析邮件" << std::endl;
    Utils::MIMEParser parser;
    Utils::ParsedMail parsedMail;
    
    if (parser.parse(rawContent, parsedMail)) {
        std::cout << "[POP3Client] MIME解析成功" << std::endl;
        
        // 提取解析后的字段
        mail.from = parsedMail.from;
        mail.to = parsedMail.to;
        mail.subject = parsedMail.subject;
        mail.date = parsedMail.date;
        
        // 优先使用纯文本正文
        if (!parsedMail.textBody.empty()) {
            mail.content = parsedMail.textBody;
            std::cout << "[POP3Client] 使用纯文本正文 (" 
                      << mail.content.length() << " 字节)" << std::endl;
        } else if (!parsedMail.htmlBody.empty()) {
            mail.content = parsedMail.htmlBody;
            std::cout << "[POP3Client] 使用HTML正文 (" 
                      << mail.content.length() << " 字节)" << std::endl;
        } else {
            mail.content = rawContent;
            std::cout << "[POP3Client] 未找到正文，使用原始内容" << std::endl;
        }
        
        // 附件信息（可以扩展MailContent结构来存储）
        if (!parsedMail.attachments.empty()) {
            std::cout << "[POP3Client] 邮件包含 " 
                      << parsedMail.attachments.size() << " 个附件" << std::endl;
        }
    } else {
        // MIME解析失败，回退到简单解析
        std::cout << "[POP3Client] MIME解析失败，使用简单解析: " 
                  << parser.getLastError() << std::endl;
        parseMailContent(rawContent, mail);
    }
    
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
            // 如果已经有数据，可能只是没有更多数据了
            if (!result.empty()) {
                std::cout << "[POP3Client] 无更多数据，已接收: " << result.length() << " 字节" << std::endl;
                break;
            }
            std::cerr << "[POP3Client] 接收多行响应失败" << std::endl;
            break;
        }
        
        result += chunk;
        
        // 检查多种可能的结束标记格式
        // 标准格式: \r\n.\r\n
        // 宽松格式: \n.\n 或 \n.\r\n
        if (result.find("\r\n.\r\n") != std::string::npos ||
            result.find("\n.\n") != std::string::npos ||
            result.find("\n.\r\n") != std::string::npos) {
            foundEnd = true;
        }
    }
    
    // 移除结束标记（尝试多种格式）
    size_t endPos = result.find("\r\n.\r\n");
    if (endPos != std::string::npos) {
        result = result.substr(0, endPos);
    } else {
        endPos = result.find("\n.\r\n");
        if (endPos != std::string::npos) {
            result = result.substr(0, endPos);
        } else {
            endPos = result.find("\n.\n");
            if (endPos != std::string::npos) {
                result = result.substr(0, endPos);
            }
        }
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

bool POP3Client::sendSTAT(int& count, size_t& size) {
    std::cout << "[POP3Client] 发送STAT命令" << std::endl;
    
    if (!sendCommand("STAT")) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("STAT命令失败: " + response);
        return false;
    }
    
    // 解析响应：+OK count size
    // 例如：+OK 2 320
    std::istringstream iss(response);
    std::string ok;
    iss >> ok >> count >> size;
    
    std::cout << "[POP3Client] 邮件数量: " << count 
              << ", 总大小: " << size << " 字节" << std::endl;
    
    return true;
}

bool POP3Client::sendLIST(std::vector<MailInfo>& mailList) {
    std::cout << "[POP3Client] 发送LIST命令" << std::endl;
    
    if (!sendCommand("LIST")) {
        return false;
    }
    
    // LIST命令返回多行响应，格式：
    // +OK
    // 1 120
    // 2 200
    // .
    // 
    // 直接读取完整的多行响应
    std::string fullResponse;
    if (!m_socket->receive(fullResponse, 8192, 10000)) {
        setLastError("读取LIST响应失败");
        return false;
    }
    
    std::cout << "[POP3Client] 服务器响应: +OK" << std::endl;
    
    // 查找第一个换行符，提取第一行进行验证
    size_t firstNewline = fullResponse.find('\n');
    if (firstNewline == std::string::npos) {
        setLastError("LIST响应格式错误");
        return false;
    }
    
    std::string firstLine = fullResponse.substr(0, firstNewline);
    // 移除可能的\r
    if (!firstLine.empty() && firstLine.back() == '\r') {
        firstLine.pop_back();
    }
    
    if (!isPositiveResponse(firstLine)) {
        setLastError("LIST命令失败: " + firstLine);
        return false;
    }
    
    // 提取邮件列表数据（跳过第一行"+OK"）
    std::string listData = fullResponse.substr(firstNewline + 1);
    
    // 移除结束标记
    size_t endPos = listData.find("\r\n.\r\n");
    if (endPos != std::string::npos) {
        listData = listData.substr(0, endPos);
    } else {
        endPos = listData.find("\n.\n");
        if (endPos != std::string::npos) {
            listData = listData.substr(0, endPos);
        } else {
            endPos = listData.find("\n.\r\n");
            if (endPos != std::string::npos) {
                listData = listData.substr(0, endPos);
            }
        }
    }
    
    // 解析每一行
    std::istringstream iss(listData);
    std::string line;
    mailList.clear();
    
    while (std::getline(iss, line)) {
        // 跳过空行
        if (line.empty() || line == "\r") {
            continue;
        }
        
        // 移除末尾的\r
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        // 解析：mailId size
        int id;
        size_t mailSize;
        std::istringstream lineStream(line);
        if (lineStream >> id >> mailSize) {
            mailList.push_back(MailInfo(id, mailSize));
            std::cout << "[POP3Client] 邮件#" << id << ": " 
                      << mailSize << " 字节" << std::endl;
        }
    }
    
    std::cout << "[POP3Client] 共列出 " << mailList.size() << " 封邮件" << std::endl;
    
    return true;
}

bool POP3Client::sendRETR(int mailId, std::string& content) {
    std::cout << "[POP3Client] 发送RETR命令: #" << mailId << std::endl;
    
    std::string command = "RETR " + std::to_string(mailId);
    
    if (!sendCommand(command)) {
        return false;
    }
    
    // 读取第一行响应
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("RETR命令失败: " + response);
        return false;
    }
    
    // 读取邮件内容（多行响应）
    content = readMultilineResponse();
    
    std::cout << "[POP3Client] 邮件接收完成，大小: " 
              << content.length() << " 字节" << std::endl;
    
    return true;
}

bool POP3Client::sendTOP(int mailId, int lines, std::string& content) {
    std::cout << "[POP3Client] 发送TOP命令: #" << mailId 
              << " (前" << lines << "行)" << std::endl;
    
    std::string command = "TOP " + std::to_string(mailId) + " " + std::to_string(lines);
    
    if (!sendCommand(command)) {
        return false;
    }
    
    // 读取第一行响应
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("TOP命令失败（服务器可能不支持TOP命令）: " + response);
        return false;
    }
    
    // 读取邮件头和前N行（多行响应）
    content = readMultilineResponse();
    
    std::cout << "[POP3Client] TOP响应接收完成，大小: " 
              << content.length() << " 字节" << std::endl;
    
    return true;
}

bool POP3Client::sendDELE(int mailId) {
    std::cout << "[POP3Client] 发送DELE命令: #" << mailId << std::endl;
    
    std::string command = "DELE " + std::to_string(mailId);
    
    if (!sendCommand(command)) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("DELE命令失败: " + response);
        return false;
    }
    
    std::cout << "[POP3Client] 邮件#" << mailId << " 已标记为删除" << std::endl;
    
    return true;
}

bool POP3Client::sendRSET() {
    std::cout << "[POP3Client] 发送RSET命令" << std::endl;
    
    if (!sendCommand("RSET")) {
        return false;
    }
    
    std::string response = readResponse();
    std::cout << "[POP3Client] 服务器响应: " << response << std::endl;
    
    if (!isPositiveResponse(response)) {
        setLastError("RSET命令失败: " + response);
        return false;
    }
    
    std::cout << "[POP3Client] 所有删除标记已取消" << std::endl;
    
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
// 邮件解析辅助方法
// ============================================================================

void POP3Client::parseMailContent(const std::string& raw, MailContent& mail) {
    std::cout << "[POP3Client] 解析邮件内容" << std::endl;
    
    // 提取邮件头部字段
    mail.from = extractHeader(raw, "From");
    mail.to = extractHeader(raw, "To");
    mail.subject = extractHeader(raw, "Subject");
    mail.date = extractHeader(raw, "Date");
    
    // 解码可能的MIME编码头部
    if (!mail.subject.empty()) {
        mail.subject = decodeHeader(mail.subject);
    }
    
    // 分离头部和正文
    // 邮件头和正文之间有一个空行（\r\n\r\n）
    size_t bodyStart = raw.find("\r\n\r\n");
    if (bodyStart != std::string::npos) {
        mail.content = raw.substr(bodyStart + 4);  // 跳过\r\n\r\n
    } else {
        // 如果没找到，尝试\n\n
        bodyStart = raw.find("\n\n");
        if (bodyStart != std::string::npos) {
            mail.content = raw.substr(bodyStart + 2);
        } else {
            mail.content = raw;  // 没有明显分隔，全部作为内容
        }
    }
    
    std::cout << "[POP3Client] 邮件解析完成" << std::endl;
    std::cout << "[POP3Client]   发件人: " << mail.from << std::endl;
    std::cout << "[POP3Client]   收件人: " << mail.to << std::endl;
    std::cout << "[POP3Client]   主题: " << mail.subject << std::endl;
    std::cout << "[POP3Client]   日期: " << mail.date << std::endl;
}

std::string POP3Client::extractHeader(const std::string& content, 
                                      const std::string& headerName) {
    // 查找头部字段
    // 格式：HeaderName: value
    std::string searchStr = headerName + ": ";
    size_t pos = content.find(searchStr);
    
    if (pos == std::string::npos) {
        // 尝试不区分大小写查找
        std::string contentLower = content;
        std::string headerLower = headerName;
        std::transform(contentLower.begin(), contentLower.end(), 
                      contentLower.begin(), ::tolower);
        std::transform(headerLower.begin(), headerLower.end(), 
                      headerLower.begin(), ::tolower);
        
        searchStr = headerLower + ": ";
        pos = contentLower.find(searchStr);
        
        if (pos == std::string::npos) {
            return "";
        }
        
        // 使用原始content的位置
        pos = content.find(":", pos);
        if (pos == std::string::npos) {
            return "";
        }
        pos += 2;  // 跳过": "
    } else {
        pos += searchStr.length();
    }
    
    // 找到行尾
    size_t endPos = content.find("\r\n", pos);
    if (endPos == std::string::npos) {
        endPos = content.find("\n", pos);
        if (endPos == std::string::npos) {
            endPos = content.length();
        }
    }
    
    std::string value = content.substr(pos, endPos - pos);
    
    // 处理折叠头部（多行头部）
    // 如果下一行以空格或制表符开头，则是续行
    size_t nextLinePos = endPos;
    while (nextLinePos < content.length()) {
        // 跳过\r\n
        if (content[nextLinePos] == '\r') nextLinePos++;
        if (content[nextLinePos] == '\n') nextLinePos++;
        
        // 检查是否是续行
        if (nextLinePos < content.length() && 
            (content[nextLinePos] == ' ' || content[nextLinePos] == '\t')) {
            // 这是续行，找到这一行的结尾
            size_t lineEnd = content.find("\r\n", nextLinePos);
            if (lineEnd == std::string::npos) {
                lineEnd = content.find("\n", nextLinePos);
                if (lineEnd == std::string::npos) {
                    lineEnd = content.length();
                }
            }
            
            value += " " + content.substr(nextLinePos + 1, lineEnd - nextLinePos - 1);
            nextLinePos = lineEnd;
        } else {
            break;
        }
    }
    
    return value;
}

std::string POP3Client::decodeHeader(const std::string& encoded) {
    // 处理RFC 2047编码的邮件头
    // 格式：=?charset?encoding?encoded-text?=
    // 例如：=?UTF-8?B?5Lit5paH5rWL6K+V?= (中文测试)
    //       =?GB2312?B?base64text?=
    
    // 检查是否包含MIME编码
    if (encoded.find("=?") == std::string::npos) {
        return encoded;  // 不是编码的，直接返回
    }
    
    std::cout << "[POP3Client] 解码MIME编码头部" << std::endl;
    
    std::string result = encoded;
    size_t pos = 0;
    
    // 查找并处理所有编码块
    while ((pos = result.find("=?", pos)) != std::string::npos) {
        // 查找编码块结尾
        size_t endPos = result.find("?=", pos + 2);
        if (endPos == std::string::npos) {
            break;  // 没有找到结束标记
        }
        
        // 提取完整的编码块：=?charset?encoding?text?=
        std::string encodedBlock = result.substr(pos, endPos - pos + 2);
        
        std::cout << "[POP3Client] 发现编码块: " << encodedBlock << std::endl;
        
        // 解析编码块的各个部分
        // 格式：=?charset?encoding?encoded-text?=
        size_t q1 = encodedBlock.find('?', 2);           // 第一个?（charset后面）
        size_t q2 = encodedBlock.find('?', q1 + 1);     // 第二个?（encoding后面）
        size_t q3 = encodedBlock.find("?=", q2 + 1);    // 第三个?（text后面）
        
        if (q1 != std::string::npos && q2 != std::string::npos && q3 != std::string::npos) {
            // 提取各部分
            std::string charset = encodedBlock.substr(2, q1 - 2);
            std::string encoding = encodedBlock.substr(q1 + 1, q2 - q1 - 1);
            std::string encodedText = encodedBlock.substr(q2 + 1, q3 - q2 - 1);
            
            std::cout << "[POP3Client]   字符集: " << charset << std::endl;
            std::cout << "[POP3Client]   编码方式: " << encoding << std::endl;
            std::cout << "[POP3Client]   编码文本长度: " << encodedText.length() << std::endl;
            
            std::string decoded;
            
            // 根据编码方式解码
            if (encoding == "B" || encoding == "b") {
                // Base64编码
                try {
                    decoded = Utils::Base64::decodeString(encodedText);
                    std::cout << "[POP3Client]   Base64解码成功" << std::endl;
                } catch (...) {
                    std::cerr << "[POP3Client]   Base64解码失败，保持原样" << std::endl;
                    decoded = encodedText;
                }
            } 
            else if (encoding == "Q" || encoding == "q") {
                // Quoted-Printable编码
                // 简化处理：替换特殊字符
                decoded = encodedText;
                
                // 替换下划线为空格
                std::replace(decoded.begin(), decoded.end(), '_', ' ');
                
                // 解码=XX形式的字符
                size_t eqPos = 0;
                while ((eqPos = decoded.find('=', eqPos)) != std::string::npos) {
                    if (eqPos + 2 < decoded.length()) {
                        std::string hexStr = decoded.substr(eqPos + 1, 2);
                        try {
                            int value = std::stoi(hexStr, nullptr, 16);
                            decoded.replace(eqPos, 3, 1, static_cast<char>(value));
                        } catch (...) {
                            eqPos++;
                        }
                    } else {
                        break;
                    }
                }
                
                std::cout << "[POP3Client]   Quoted-Printable解码完成" << std::endl;
            } 
            else {
                // 未知编码，保持原样
                decoded = encodedText;
                std::cout << "[POP3Client]   未知编码方式，保持原样" << std::endl;
            }
            
            // 替换原编码块为解码后的文本
            result.replace(pos, endPos - pos + 2, decoded);
            pos += decoded.length();
        } else {
            // 格式不正确，跳过
            pos = endPos + 2;
        }
    }
    
    return result;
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

