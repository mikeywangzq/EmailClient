/**
 * @file POP3Client.h
 * @brief POP3协议客户端封装类
 * @author mikey
 * @date 2025-12-08
 * 
 * POP3 (Post Office Protocol version 3) 邮局协议第3版客户端实现。
 * 用于从邮件服务器下载和管理邮件。
 * 
 * POP3协议特点：
 * - 响应格式简单：+OK表示成功，-ERR表示失败
 * - 基于文本的命令行协议
 * - 默认端口：110（明文）或 995（SSL）
 * - 邮件编号从1开始
 * 
 * POP3标准响应：
 * - +OK: 命令执行成功
 * - -ERR: 命令执行失败
 * 
 * 基本工作流程：
 * 1. 连接到POP3服务器 → 收到+OK欢迎消息
 * 2. 发送USER命令（用户名） → +OK
 * 3. 发送PASS命令（密码） → +OK
 * 4. 事务状态：执行STAT、LIST、RETR、DELE等命令
 * 5. 发送QUIT命令 → 更新状态，执行删除操作
 */

#ifndef POP3_CLIENT_H
#define POP3_CLIENT_H

#include <string>
#include <vector>
#include <memory>
#include "core/socket/SocketClient.h"

namespace EmailClient {
namespace Core {
namespace Protocol {

/**
 * @struct MailInfo
 * @brief 邮件基本信息结构体
 * 
 * 存储邮件的编号、大小和删除状态等基本信息。
 */
struct MailInfo {
    int id;              ///< 邮件编号（从1开始）
    size_t size;         ///< 邮件大小（字节）
    bool deleted;        ///< 是否标记为删除
    
    /**
     * @brief 默认构造函数
     */
    MailInfo() : id(0), size(0), deleted(false) {}
    
    /**
     * @brief 带参数的构造函数
     * @param i 邮件编号
     * @param s 邮件大小
     */
    MailInfo(int i, size_t s) : id(i), size(s), deleted(false) {}
};

/**
 * @struct MailContent
 * @brief 邮件完整内容结构体
 * 
 * 存储解析后的邮件内容，包括发件人、收件人、主题、正文等。
 */
struct MailContent {
    int id;                          ///< 邮件编号
    std::string from;                ///< 发件人邮箱地址
    std::string to;                  ///< 收件人邮箱地址
    std::string subject;             ///< 邮件主题
    std::string date;                ///< 发送日期
    std::string content;             ///< 邮件正文内容
    std::string rawContent;          ///< 原始邮件内容（包含所有头部）
    
    /**
     * @brief 默认构造函数
     */
    MailContent() : id(0) {}
};

/**
 * @class POP3Client
 * @brief POP3协议客户端类
 * 
 * 封装了POP3协议的核心功能，提供简单易用的邮件接收接口。
 * 支持用户认证、邮件查询、邮件下载、邮件删除等操作。
 * 
 * 使用示例：
 * @code
 * // 基本使用流程
 * POP3Client pop3;
 * 
 * // 1. 连接到POP3服务器
 * if (!pop3.connect("pop.qq.com", 110)) {
 *     std::cerr << "连接失败: " << pop3.getLastError() << std::endl;
 *     return;
 * }
 * 
 * // 2. 登录认证
 * if (!pop3.login("test@qq.com", "your_auth_code")) {
 *     std::cerr << "登录失败: " << pop3.getLastError() << std::endl;
 *     return;
 * }
 * 
 * // 3. 获取邮件统计信息
 * int mailCount = 0;
 * size_t totalSize = 0;
 * if (pop3.getMailCount(mailCount, totalSize)) {
 *     std::cout << "邮箱中有 " << mailCount << " 封邮件" << std::endl;
 *     std::cout << "总大小: " << totalSize << " 字节" << std::endl;
 * }
 * 
 * // 4. 列出所有邮件
 * std::vector<MailInfo> mailList;
 * if (pop3.listMails(mailList)) {
 *     for (const auto& mail : mailList) {
 *         std::cout << "邮件 #" << mail.id << ": " << mail.size << " 字节" << std::endl;
 *     }
 * }
 * 
 * // 5. 获取第一封邮件的内容
 * MailContent mail;
 * if (pop3.retrieveMail(1, mail)) {
 *     std::cout << "发件人: " << mail.from << std::endl;
 *     std::cout << "主题: " << mail.subject << std::endl;
 *     std::cout << "内容: " << mail.content << std::endl;
 * }
 * 
 * // 6. 标记删除邮件（可选）
 * // pop3.deleteMail(1);
 * 
 * // 7. 断开连接（执行删除操作）
 * pop3.disconnect();
 * @endcode
 * 
 * @note POP3服务器通常需要授权码而非登录密码
 * @note 删除操作在QUIT命令执行后才会真正生效
 */
class POP3Client {
public:
    /**
     * @brief 默认构造函数
     * 
     * 创建一个POP3客户端实例，初始化所有成员变量。
     */
    POP3Client();
    
    /**
     * @brief 析构函数
     * 
     * 自动断开连接并释放资源。
     */
    ~POP3Client();
    
    // 禁用拷贝构造和拷贝赋值
    POP3Client(const POP3Client&) = delete;
    POP3Client& operator=(const POP3Client&) = delete;
    
    // ========================================================================
    // 连接管理
    // ========================================================================
    
    /**
     * @brief 连接到POP3服务器
     * 
     * 建立与POP3服务器的TCP连接，并接收服务器的欢迎消息。
     * 
     * @param server POP3服务器地址（域名或IP地址）
     * @param port POP3服务器端口号，默认110（明文）
     * @return true 连接成功
     * @return false 连接失败，可通过getLastError()获取错误信息
     * 
     * @note 连接成功后需要调用login()进行认证
     * @note 常用POP3服务器：
     *       - QQ邮箱: pop.qq.com:110 或 pop.qq.com:995(SSL)
     *       - 163邮箱: pop.163.com:110
     *       - Gmail: pop.gmail.com:995(SSL)
     * 
     * @par 使用示例：
     * @code
     * if (!pop3.connect("pop.qq.com", 110)) {
     *     std::cerr << "连接失败: " << pop3.getLastError() << std::endl;
     * }
     * @endcode
     */
    bool connect(const std::string& server, int port = 110);
    
    /**
     * @brief 断开与POP3服务器的连接
     * 
     * 发送QUIT命令并关闭Socket连接。
     * QUIT命令会触发服务器执行所有标记为删除的邮件的实际删除操作。
     * 
     * @note 该方法是幂等的，可以多次调用
     * @note 析构函数会自动调用此方法
     */
    void disconnect();
    
    /**
     * @brief 检查是否已连接到服务器
     * 
     * @return true 当前已连接
     * @return false 当前未连接或连接已断开
     */
    bool isConnected() const;
    
    // ========================================================================
    // 认证功能
    // ========================================================================
    
    /**
     * @brief 使用用户名和密码进行POP3认证
     * 
     * 依次发送USER和PASS命令进行身份认证。
     * 
     * @param username 邮箱账号（完整邮箱地址）
     * @param password 密码或授权码
     * @return true 认证成功
     * @return false 认证失败，可通过getLastError()获取错误信息
     * 
     * @note 必须先调用connect()连接到服务器
     * @note QQ邮箱、163邮箱等需要使用授权码而非登录密码
     * @note 认证成功后才能执行邮件操作命令
     * 
     * @par 使用示例：
     * @code
     * if (!pop3.login("user@qq.com", "authorization_code")) {
     *     std::cerr << "认证失败: " << pop3.getLastError() << std::endl;
     * }
     * @endcode
     */
    bool login(const std::string& username, const std::string& password);
    
    // ========================================================================
    // 邮件统计和查询
    // ========================================================================
    
    /**
     * @brief 获取邮箱中的邮件数量和总大小
     * 
     * 使用STAT命令查询邮箱统计信息。
     * 
     * @param mailCount 输出参数，邮件数量
     * @param totalSize 输出参数，所有邮件的总大小（字节）
     * @return true 查询成功
     * @return false 查询失败，可通过getLastError()获取错误信息
     * 
     * @note 必须先认证成功
     * @note 已标记删除的邮件不计入统计
     * 
     * @par 使用示例：
     * @code
     * int count;
     * size_t size;
     * if (pop3.getMailCount(count, size)) {
     *     std::cout << "邮箱有 " << count << " 封邮件，共 " << size << " 字节" << std::endl;
     * }
     * @endcode
     */
    bool getMailCount(int& mailCount, size_t& totalSize);
    
    /**
     * @brief 列出所有邮件的信息
     * 
     * 使用LIST命令获取邮箱中所有邮件的编号和大小。
     * 
     * @param mailList 输出参数，邮件信息列表
     * @return true 查询成功
     * @return false 查询失败，可通过getLastError()获取错误信息
     * 
     * @note 邮件编号从1开始
     * @note 已标记删除的邮件不会出现在列表中
     * 
     * @par 使用示例：
     * @code
     * std::vector<MailInfo> mails;
     * if (pop3.listMails(mails)) {
     *     for (const auto& mail : mails) {
     *         std::cout << "邮件#" << mail.id << ": " << mail.size << " 字节" << std::endl;
     *     }
     * }
     * @endcode
     */
    bool listMails(std::vector<MailInfo>& mailList);
    
    /**
     * @brief 获取指定邮件的信息
     * 
     * 使用LIST命令查询单个邮件的大小。
     * 
     * @param mailId 邮件编号（从1开始）
     * @param info 输出参数，邮件信息
     * @return true 查询成功
     * @return false 查询失败（邮件不存在或已删除）
     * 
     * @par 使用示例：
     * @code
     * MailInfo info;
     * if (pop3.getMailInfo(1, info)) {
     *     std::cout << "邮件大小: " << info.size << " 字节" << std::endl;
     * }
     * @endcode
     */
    bool getMailInfo(int mailId, MailInfo& info);
    
    // ========================================================================
    // 邮件内容获取
    // ========================================================================
    
    /**
     * @brief 获取完整邮件内容
     * 
     * 使用RETR命令下载指定邮件的完整内容，并解析邮件头。
     * 
     * @param mailId 邮件编号（从1开始）
     * @param mail 输出参数，解析后的邮件内容
     * @return true 获取成功
     * @return false 获取失败，可通过getLastError()获取错误信息
     * 
     * @note 会自动解析邮件头部（From、To、Subject、Date等）
     * @note 大邮件可能需要较长时间下载
     * @note 原始邮件内容存储在mail.rawContent中
     * 
     * @par 使用示例：
     * @code
     * MailContent mail;
     * if (pop3.retrieveMail(1, mail)) {
     *     std::cout << "发件人: " << mail.from << std::endl;
     *     std::cout << "主题: " << mail.subject << std::endl;
     *     std::cout << "日期: " << mail.date << std::endl;
     *     std::cout << "正文: " << mail.content << std::endl;
     * }
     * @endcode
     */
    bool retrieveMail(int mailId, MailContent& mail);
    
    /**
     * @brief 获取邮件头和前N行正文
     * 
     * 使用TOP命令获取邮件头部和指定行数的正文。
     * 适用于快速预览邮件内容而不下载完整邮件。
     * 
     * @param mailId 邮件编号（从1开始）
     * @param lines 要获取的正文行数
     * @param header 输出参数，邮件头和部分正文
     * @return true 获取成功
     * @return false 获取失败
     * 
     * @note 某些POP3服务器可能不支持TOP命令
     * @note lines=0表示只获取邮件头
     * 
     * @par 使用示例：
     * @code
     * std::string preview;
     * if (pop3.retrieveMailTop(1, 10, preview)) {
     *     std::cout << "邮件预览:\n" << preview << std::endl;
     * }
     * @endcode
     */
    bool retrieveMailTop(int mailId, int lines, std::string& header);
    
    // ========================================================================
    // 邮件管理
    // ========================================================================
    
    /**
     * @brief 标记邮件为删除
     * 
     * 使用DELE命令标记指定邮件为删除状态。
     * 邮件不会立即删除，而是在QUIT命令执行后才真正删除。
     * 
     * @param mailId 邮件编号（从1开始）
     * @return true 标记成功
     * @return false 标记失败（邮件不存在或已删除）
     * 
     * @note 删除操作可以通过resetDelete()撤销（在QUIT之前）
     * @note QUIT命令执行后，标记删除的邮件将被永久删除
     * 
     * @par 使用示例：
     * @code
     * if (pop3.deleteMail(1)) {
     *     std::cout << "邮件已标记为删除" << std::endl;
     * }
     * @endcode
     */
    bool deleteMail(int mailId);
    
    /**
     * @brief 取消所有删除标记
     * 
     * 使用RSET命令撤销所有DELE命令的删除标记。
     * 
     * @return true 重置成功
     * @return false 重置失败
     * 
     * @note 只能在QUIT命令之前使用
     * @note 会恢复所有被标记删除的邮件
     * 
     * @par 使用示例：
     * @code
     * pop3.deleteMail(1);
     * pop3.deleteMail(2);
     * // 改变主意，不删除了
     * pop3.resetDelete();
     * @endcode
     */
    bool resetDelete();
    
    // ========================================================================
    // 辅助功能
    // ========================================================================
    
    /**
     * @brief 发送空操作命令
     * 
     * 使用NOOP命令保持与服务器的连接活跃。
     * 
     * @return true 命令成功
     * @return false 命令失败
     * 
     * @note 用于防止长时间无操作导致连接超时
     * @note 服务器会返回+OK响应但不执行任何操作
     */
    bool noop();
    
    /**
     * @brief 获取最后一次操作的错误信息
     * 
     * @return std::string 错误信息描述
     * 
     * @note 当操作返回false时，调用此方法获取详细错误信息
     * @note 包括POP3协议错误和服务器返回的错误消息
     */
    std::string getLastError() const;

private:
    // ========================================================================
    // POP3命令发送和响应处理
    // ========================================================================
    
    /**
     * @brief 发送POP3命令
     * 
     * @param command POP3命令字符串（不含\r\n）
     * @return true 命令发送成功且收到+OK响应
     * @return false 命令发送失败或收到-ERR响应
     */
    bool sendCommand(const std::string& command);
    
    /**
     * @brief 从服务器读取单行响应
     * 
     * @return std::string 服务器响应字符串
     */
    std::string readResponse();
    
    /**
     * @brief 从服务器读取多行响应
     * 
     * 多行响应以单独一行的"."结束。
     * 
     * @return std::string 完整的多行响应内容
     */
    std::string readMultilineResponse();
    
    /**
     * @brief 判断响应是否为正响应
     * 
     * @param response 服务器响应字符串
     * @return true 响应以+OK开头
     * @return false 响应以-ERR开头或格式错误
     */
    bool isPositiveResponse(const std::string& response);
    
    // ========================================================================
    // POP3协议命令实现
    // ========================================================================
    
    /**
     * @brief 发送USER命令
     * 
     * @param username 用户名
     * @return true 成功
     * @return false 失败
     */
    bool sendUSER(const std::string& username);
    
    /**
     * @brief 发送PASS命令
     * 
     * @param password 密码
     * @return true 成功
     * @return false 失败
     */
    bool sendPASS(const std::string& password);
    
    /**
     * @brief 发送STAT命令
     * 
     * @param count 输出参数，邮件数量
     * @param size 输出参数，总大小
     * @return true 成功
     * @return false 失败
     */
    bool sendSTAT(int& count, size_t& size);
    
    /**
     * @brief 发送LIST命令（列出所有邮件）
     * 
     * @param mailList 输出参数，邮件列表
     * @return true 成功
     * @return false 失败
     */
    bool sendLIST(std::vector<MailInfo>& mailList);
    
    /**
     * @brief 发送RETR命令
     * 
     * @param mailId 邮件编号
     * @param content 输出参数，邮件内容
     * @return true 成功
     * @return false 失败
     */
    bool sendRETR(int mailId, std::string& content);
    
    /**
     * @brief 发送TOP命令
     * 
     * @param mailId 邮件编号
     * @param lines 行数
     * @param content 输出参数，邮件头和部分内容
     * @return true 成功
     * @return false 失败
     */
    bool sendTOP(int mailId, int lines, std::string& content);
    
    /**
     * @brief 发送DELE命令
     * 
     * @param mailId 邮件编号
     * @return true 成功
     * @return false 失败
     */
    bool sendDELE(int mailId);
    
    /**
     * @brief 发送RSET命令
     * 
     * @return true 成功
     * @return false 失败
     */
    bool sendRSET();
    
    /**
     * @brief 发送QUIT命令
     * 
     * @return true 成功
     * @return false 失败
     */
    bool sendQUIT();
    
    // ========================================================================
    // 邮件解析辅助方法
    // ========================================================================
    
    /**
     * @brief 解析原始邮件内容
     * 
     * 从原始邮件中提取发件人、收件人、主题、日期和正文。
     * 
     * @param raw 原始邮件内容
     * @param mail 输出参数，解析后的邮件结构
     */
    void parseMailContent(const std::string& raw, MailContent& mail);
    
    /**
     * @brief 从邮件内容中提取指定头部字段
     * 
     * @param content 邮件内容
     * @param headerName 头部字段名（如"From"、"Subject"）
     * @return std::string 头部字段的值
     */
    std::string extractHeader(const std::string& content, const std::string& headerName);
    
    /**
     * @brief 解码MIME编码的头部
     * 
     * 处理=?charset?encoding?text?=格式的编码头部。
     * 
     * @param encoded 编码后的字符串
     * @return std::string 解码后的字符串
     */
    std::string decodeHeader(const std::string& encoded);
    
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
    
    std::string m_server;                ///< POP3服务器地址
    int m_port;                          ///< POP3服务器端口
    std::string m_username;              ///< 登录用户名
    bool m_authenticated;                ///< 认证状态标志
    std::string m_lastError;             ///< 最后的错误信息
};

} // namespace Protocol
} // namespace Core
} // namespace EmailClient

#endif // POP3_CLIENT_H

