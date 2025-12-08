/**
 * @file SMTPClient.h
 * @brief SMTP协议客户端封装类
 * @author mikey
 * @date 2025-12-08
 * 
 * SMTP (Simple Mail Transfer Protocol) 简单邮件传输协议客户端实现。
 * 支持基本的邮件发送功能，包括认证、设置收发件人、主题、正文等。
 * 
 * SMTP标准响应码：
 * - 220: 服务就绪
 * - 250: 请求完成
 * - 354: 开始邮件输入
 * - 221: 关闭连接
 * - 535: 认证失败
 * - 550: 邮箱不可用
 * 
 * 基本流程：
 * 1. 连接到SMTP服务器
 * 2. 发送EHLO握手
 * 3. 进行AUTH LOGIN认证
 * 4. 发送MAIL FROM（发件人）
 * 5. 发送RCPT TO（收件人）
 * 6. 发送DATA和邮件内容
 * 7. 发送QUIT关闭连接
 */

#ifndef SMTP_CLIENT_H
#define SMTP_CLIENT_H

#include <string>
#include <vector>
#include <memory>
#include "core/socket/SocketClient.h"
#include "core/utils/Base64.h"

namespace EmailClient {
namespace Core {
namespace Protocol {

/**
 * @class SMTPClient
 * @brief SMTP协议客户端类
 * 
 * 封装了SMTP协议的核心功能，提供简单易用的邮件发送接口。
 * 支持AUTH LOGIN认证方式，适用于大多数邮件服务商（QQ邮箱、163邮箱等）。
 * 
 * 使用示例：
 * @code
 * // 基本使用
 * SMTPClient smtp;
 * 
 * // 1. 连接到SMTP服务器
 * if (!smtp.connect("smtp.qq.com", 587)) {
 *     std::cerr << "连接失败: " << smtp.getLastError() << std::endl;
 *     return;
 * }
 * 
 * // 2. 登录认证
 * if (!smtp.login("test@qq.com", "your_auth_code")) {
 *     std::cerr << "登录失败: " << smtp.getLastError() << std::endl;
 *     return;
 * }
 * 
 * // 3. 设置邮件信息
 * smtp.setFrom("test@qq.com");
 * smtp.addRecipient("receiver@163.com");
 * smtp.addCc("cc@gmail.com");  // 可选
 * smtp.setSubject("测试邮件");
 * smtp.setContent("这是一封测试邮件。\n\n发送时间: 2025-12-08");
 * 
 * // 4. 发送邮件
 * if (!smtp.sendMail()) {
 *     std::cerr << "发送失败: " << smtp.getLastError() << std::endl;
 * } else {
 *     std::cout << "邮件发送成功！" << std::endl;
 * }
 * 
 * // 5. 断开连接
 * smtp.disconnect();
 * @endcode
 * 
 * @note QQ邮箱等服务商需要使用授权码而非登录密码
 * @note 默认使用端口587（STARTTLS），部分服务商也支持25端口
 */
class SMTPClient {
public:
    /**
     * @brief 默认构造函数
     * 
     * 创建一个SMTP客户端实例，初始化所有成员变量。
     */
    SMTPClient();
    
    /**
     * @brief 析构函数
     * 
     * 自动断开连接并释放资源。
     */
    ~SMTPClient();
    
    // 禁用拷贝构造和拷贝赋值
    SMTPClient(const SMTPClient&) = delete;
    SMTPClient& operator=(const SMTPClient&) = delete;
    
    // ========================================================================
    // 连接管理
    // ========================================================================
    
    /**
     * @brief 连接到SMTP服务器
     * 
     * 建立与SMTP服务器的TCP连接，并接收服务器的欢迎消息。
     * 
     * @param server SMTP服务器地址（域名或IP地址）
     * @param port SMTP服务器端口号，默认587（常用端口：25, 465, 587）
     * @return true 连接成功
     * @return false 连接失败，可通过getLastError()获取错误信息
     * 
     * @note 连接成功后需要调用login()进行认证
     * @note 常用SMTP服务器：
     *       - QQ邮箱: smtp.qq.com:587
     *       - 163邮箱: smtp.163.com:25
     *       - Gmail: smtp.gmail.com:587
     * 
     * @par 使用示例：
     * @code
     * if (!smtp.connect("smtp.qq.com", 587)) {
     *     std::cerr << "连接失败: " << smtp.getLastError() << std::endl;
     * }
     * @endcode
     */
    bool connect(const std::string& server, int port = 587);
    
    /**
     * @brief 断开与SMTP服务器的连接
     * 
     * 发送QUIT命令并关闭Socket连接。
     * 该方法是幂等的，可以多次调用而不会产生副作用。
     * 
     * @note 析构函数会自动调用此方法
     */
    void disconnect();
    
    /**
     * @brief 检查是否已连接到服务器
     * 
     * @return true 已连接且Socket处于活动状态
     * @return false 未连接或连接已断开
     */
    bool isConnected() const;
    
    // ========================================================================
    // 认证功能
    // ========================================================================
    
    /**
     * @brief 使用用户名和密码进行SMTP认证
     * 
     * 使用AUTH LOGIN方式进行认证，用户名和密码会自动进行Base64编码。
     * 
     * @param username 邮箱账号（完整邮箱地址）
     * @param password 密码或授权码
     * @return true 认证成功
     * @return false 认证失败，可通过getLastError()获取错误信息
     * 
     * @note 必须先调用connect()连接到服务器
     * @note QQ邮箱、163邮箱等需要使用授权码而非登录密码
     * @note 认证成功后才能发送邮件
     * 
     * @par 使用示例：
     * @code
     * if (!smtp.login("user@qq.com", "authorization_code")) {
     *     std::cerr << "认证失败: " << smtp.getLastError() << std::endl;
     * }
     * @endcode
     */
    bool login(const std::string& username, const std::string& password);
    
    // ========================================================================
    // 邮件信息设置
    // ========================================================================
    
    /**
     * @brief 设置发件人邮箱地址
     * 
     * @param from 发件人邮箱地址（如：sender@example.com）
     * 
     * @note 发件人地址通常需要与登录账号一致
     * @note 必须在发送邮件前设置
     * 
     * @par 使用示例：
     * @code
     * smtp.setFrom("myemail@qq.com");
     * @endcode
     */
    void setFrom(const std::string& from);
    
    /**
     * @brief 添加收件人邮箱地址
     * 
     * 可以多次调用以添加多个收件人。
     * 
     * @param to 收件人邮箱地址（如：receiver@example.com）
     * 
     * @note 至少需要添加一个收件人
     * @note 可以添加多个收件人，所有收件人都能看到邮件
     * 
     * @par 使用示例：
     * @code
     * smtp.addRecipient("user1@163.com");
     * smtp.addRecipient("user2@gmail.com");
     * @endcode
     */
    void addRecipient(const std::string& to);
    
    /**
     * @brief 添加抄送（Carbon Copy）收件人
     * 
     * 抄送的收件人可以看到邮件，且所有人都能看到抄送列表。
     * 
     * @param cc 抄送收件人邮箱地址
     * 
     * @note 可选功能，可以不添加抄送
     * @note 可以添加多个抄送收件人
     * 
     * @par 使用示例：
     * @code
     * smtp.addCc("manager@company.com");
     * @endcode
     */
    void addCc(const std::string& cc);
    
    /**
     * @brief 添加密送（Blind Carbon Copy）收件人
     * 
     * 密送的收件人可以收到邮件，但其他收件人看不到密送列表。
     * 
     * @param bcc 密送收件人邮箱地址
     * 
     * @note 可选功能，可以不添加密送
     * @note 可以添加多个密送收件人
     * @note 密送收件人对其他收件人不可见
     * 
     * @par 使用示例：
     * @code
     * smtp.addBcc("secret@example.com");
     * @endcode
     */
    void addBcc(const std::string& bcc);
    
    /**
     * @brief 设置邮件主题
     * 
     * @param subject 邮件主题内容
     * 
     * @note 主题支持中文，会自动进行UTF-8编码
     * @note 建议主题简短明了
     * 
     * @par 使用示例：
     * @code
     * smtp.setSubject("重要通知：系统维护");
     * @endcode
     */
    void setSubject(const std::string& subject);
    
    /**
     * @brief 设置邮件正文内容
     * 
     * @param content 邮件正文内容
     * 
     * @note 支持纯文本格式
     * @note 支持中文和换行符（\n）
     * @note 如需发送HTML格式，需要设置Content-Type（当前版本暂不支持）
     * 
     * @par 使用示例：
     * @code
     * smtp.setContent("尊敬的用户：\n\n您好！\n\n此邮件为测试邮件。");
     * @endcode
     */
    void setContent(const std::string& content);
    
    // ========================================================================
    // 清除设置
    // ========================================================================
    
    /**
     * @brief 清除所有收件人列表
     * 
     * 清除普通收件人、抄送和密送的所有地址。
     * 用于发送下一封邮件前重置收件人。
     */
    void clearRecipients();
    
    /**
     * @brief 清除邮件内容
     * 
     * 清除发件人、收件人、主题、正文等所有邮件信息。
     * 用于发送新邮件前重置所有设置。
     * 
     * @note 不会清除认证状态和服务器连接
     */
    void clearMessage();
    
    // ========================================================================
    // 邮件发送
    // ========================================================================
    
    /**
     * @brief 发送邮件
     * 
     * 按照SMTP协议流程发送邮件：
     * 1. 检查连接和认证状态
     * 2. 验证邮件信息完整性
     * 3. 发送MAIL FROM命令
     * 4. 发送RCPT TO命令（包括收件人、抄送、密送）
     * 5. 发送DATA命令和邮件内容
     * 6. 等待服务器确认
     * 
     * @return true 邮件发送成功
     * @return false 发送失败，可通过getLastError()获取错误信息
     * 
     * @note 发送前必须设置：发件人、至少一个收件人、主题、正文
     * @note 发送前必须已连接并认证
     * @note 发送成功后邮件信息不会自动清除，需手动调用clearMessage()
     * 
     * @par 使用示例：
     * @code
     * if (smtp.sendMail()) {
     *     std::cout << "邮件发送成功！" << std::endl;
     * } else {
     *     std::cerr << "发送失败: " << smtp.getLastError() << std::endl;
     * }
     * @endcode
     */
    bool sendMail();
    
    // ========================================================================
    // 错误信息
    // ========================================================================
    
    /**
     * @brief 获取最后一次操作的错误信息
     * 
     * @return std::string 错误信息描述
     * 
     * @note 当操作返回false时，调用此方法获取详细错误信息
     * @note 包括SMTP协议错误码和服务器返回的消息
     * 
     * @par 使用示例：
     * @code
     * if (!smtp.connect("smtp.qq.com", 587)) {
     *     std::cerr << "错误: " << smtp.getLastError() << std::endl;
     * }
     * @endcode
     */
    std::string getLastError() const;

private:
    // ========================================================================
    // SMTP命令发送和响应处理
    // ========================================================================
    
    /**
     * @brief 发送SMTP命令并验证响应码
     * 
     * @param command SMTP命令字符串（不含\r\n）
     * @param expectedCode 期望的响应码（如250）
     * @return true 命令执行成功且响应码匹配
     * @return false 命令失败或响应码不匹配
     */
    bool sendCommand(const std::string& command, int expectedCode);
    
    /**
     * @brief 发送SMTP命令，支持多个可接受的响应码
     * 
     * @param command SMTP命令字符串
     * @param expectedCodes 可接受的响应码列表
     * @return true 命令执行成功且响应码在列表中
     * @return false 命令失败
     */
    bool sendCommand(const std::string& command, 
                     const std::vector<int>& expectedCodes);
    
    /**
     * @brief 从服务器读取响应
     * 
     * @return std::string 服务器响应的完整字符串
     */
    std::string readResponse();
    
    /**
     * @brief 解析SMTP响应码
     * 
     * SMTP响应格式：[响应码] [消息]
     * 例如：250 OK
     * 
     * @param response 服务器响应字符串
     * @return int 响应码（如250），解析失败返回-1
     */
    int parseResponseCode(const std::string& response);
    
    // ========================================================================
    // SMTP协议步骤方法
    // ========================================================================
    
    /**
     * @brief 发送EHLO握手命令
     * 
     * EHLO (Extended Hello) 是SMTP扩展握手命令。
     * 
     * @return true 握手成功
     * @return false 握手失败
     */
    bool sendEHLO();
    
    /**
     * @brief 发送AUTH LOGIN认证
     * 
     * 使用AUTH LOGIN方式进行认证：
     * 1. 发送 AUTH LOGIN
     * 2. 发送Base64编码的用户名
     * 3. 发送Base64编码的密码
     * 
     * @return true 认证成功
     * @return false 认证失败
     */
    bool sendAUTH();
    
    /**
     * @brief 发送MAIL FROM命令
     * 
     * 指定邮件的发件人地址。
     * 
     * @return true 命令成功
     * @return false 命令失败
     */
    bool sendMAILFROM();
    
    /**
     * @brief 发送RCPT TO命令
     * 
     * 为所有收件人（包括普通收件人、抄送、密送）发送RCPT TO命令。
     * 
     * @return true 所有收件人添加成功
     * @return false 至少有一个收件人添加失败
     */
    bool sendRCPTTO();
    
    /**
     * @brief 发送DATA命令和邮件内容
     * 
     * 1. 发送DATA命令
     * 2. 发送邮件头（From, To, Subject等）
     * 3. 发送邮件正文
     * 4. 发送结束标记（单独一行的"."）
     * 
     * @return true 邮件内容发送成功
     * @return false 发送失败
     */
    bool sendDATA();
    
    // ========================================================================
    // 辅助方法
    // ========================================================================
    
    /**
     * @brief 构建完整的邮件内容
     * 
     * 包括邮件头和正文：
     * - From: 发件人
     * - To: 收件人列表
     * - Cc: 抄送列表
     * - Subject: 主题
     * - Content-Type: text/plain; charset=UTF-8
     * - 空行
     * - 正文内容
     * 
     * @return std::string 完整的邮件内容字符串
     */
    std::string buildMailContent();
    
    /**
     * @brief 验证邮箱地址格式
     * 
     * 简单验证邮箱格式是否包含@和域名。
     * 
     * @param email 待验证的邮箱地址
     * @return true 格式基本正确
     * @return false 格式错误
     */
    bool validateEmail(const std::string& email);
    
    /**
     * @brief 设置最后的错误信息
     * 
     * @param error 错误信息描述
     */
    void setLastError(const std::string& error);
    
    // ========================================================================
    // 成员变量
    // ========================================================================
    
    Socket::SocketClient* m_socket;      ///< Socket连接对象
    
    std::string m_server;                ///< SMTP服务器地址
    int m_port;                          ///< SMTP服务器端口
    std::string m_username;              ///< 登录用户名
    std::string m_password;              ///< 登录密码/授权码
    bool m_authenticated;                ///< 认证状态标志
    std::string m_lastError;             ///< 最后的错误信息
    
    // 邮件信息
    std::string m_from;                  ///< 发件人邮箱
    std::vector<std::string> m_recipients;   ///< 收件人列表
    std::vector<std::string> m_ccList;       ///< 抄送列表
    std::vector<std::string> m_bccList;      ///< 密送列表
    std::string m_subject;               ///< 邮件主题
    std::string m_content;               ///< 邮件正文
};

} // namespace Protocol
} // namespace Core
} // namespace EmailClient

#endif // SMTP_CLIENT_H

