/**
 * @file EmailClient.h
 * @brief 邮件客户端命令行交互界面主类
 * 
 * 提供完整的命令行交互界面，包括：
 *  - 账户管理（添加、删除、切换）
 *  - 发送邮件（快速发送、详细发送）
 *  - 接收邮件（列表、阅读、删除）
 *  - 友好的用户交互界面
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef EMAIL_CLIENT_H
#define EMAIL_CLIENT_H

#include <string>
#include <vector>
#include "core/protocol/SMTPClient.h"
#include "core/protocol/POP3Client.h"
#include "cli/ConfigManager.h"

// 使用 Protocol 命名空间中的类型
namespace Protocol {
    class SMTPClient;
    class POP3Client;
    struct MailInfo;
    struct MailContent;
}

/**
 * @class EmailClient
 * @brief 邮件客户端主类
 * 
 * 负责整个命令行界面的交互逻辑，整合配置管理、
 * SMTP发送和POP3接收功能。
 * 
 * 使用示例：
 * @code
 * EmailClient client;
 * client.run();  // 启动交互界面
 * @endcode
 */
class EmailClient {
public:
    /**
     * @brief 构造函数
     */
    EmailClient();
    
    /**
     * @brief 析构函数
     */
    ~EmailClient();
    
    /**
     * @brief 主运行循环
     * 
     * 启动邮件客户端，显示主菜单并处理用户输入。
     * 程序将持续运行直到用户选择退出。
     */
    void run();

private:
    // ========================================================================
    // 主菜单
    // ========================================================================
    
    /**
     * @brief 显示主菜单
     * 
     * 显示主菜单选项：
     *  1. 发送邮件
     *  2. 接收邮件
     *  3. 账户管理
     *  4. 帮助
     *  0. 退出
     */
    void showMainMenu();
    
    /**
     * @brief 处理主菜单输入
     * 
     * 根据用户选择跳转到相应的功能模块
     */
    void handleMainMenu();

    // ========================================================================
    // 账户管理菜单
    // ========================================================================
    
    /**
     * @brief 显示账户管理菜单
     * 
     * 显示账户管理选项：
     *  1. 添加新账户
     *  2. 查看账户列表
     *  3. 切换当前账户
     *  4. 删除账户
     *  0. 返回主菜单
     */
    void showAccountMenu();
    
    /**
     * @brief 处理账户管理菜单输入
     */
    void handleAccountMenu();
    
    /**
     * @brief 添加新账户
     * 
     * 引导用户输入账户信息，支持：
     *  - 快速配置（自动识别常见邮箱）
     *  - 手动配置（自定义服务器）
     */
    void addNewAccount();
    
    /**
     * @brief 添加账户 - 快速配置模式
     * 
     * 自动识别QQ、163、Gmail等常见邮箱
     */
    void addAccountQuickSetup();
    
    /**
     * @brief 添加账户 - 手动配置模式
     * 
     * 手动输入SMTP和POP3服务器信息
     */
    void addAccountManualSetup();
    
    /**
     * @brief 显示所有账户列表
     * 
     * 以表格形式显示所有已配置的账户
     */
    void listAccounts();
    
    /**
     * @brief 切换当前使用的账户
     */
    void switchAccount();
    
    /**
     * @brief 删除账户
     */
    void removeAccount();

    // ========================================================================
    // 发送邮件
    // ========================================================================
    
    /**
     * @brief 显示发送邮件菜单
     * 
     * 显示发送选项：
     *  1. 快速发送（最少输入）
     *  2. 详细发送（完整功能）
     *  0. 返回主菜单
     */
    void showSendMailMenu();
    
    /**
     * @brief 发送邮件（详细模式）
     * 
     * 支持：
     *  - 多个收件人
     *  - 多个抄送人
     *  - 自定义主题
     *  - 多行正文
     */
    void sendMail();
    
    /**
     * @brief 快速发送邮件
     * 
     * 简化版发送：只需输入收件人、主题和正文
     */
    void sendQuickMail();

    // ========================================================================
    // 接收邮件
    // ========================================================================
    
    /**
     * @brief 显示接收邮件菜单
     * 
     * 显示接收选项：
     *  1. 查看邮件列表
     *  2. 阅读邮件
     *  3. 删除邮件
     *  4. 刷新列表
     *  0. 返回主菜单
     */
    void showReceiveMenu();
    
    /**
     * @brief 处理接收邮件菜单
     */
    void handleReceiveMenu();
    
    /**
     * @brief 显示邮件列表
     * 
     * 连接到POP3服务器，获取并显示邮件列表
     */
    void listMails();
    
    /**
     * @brief 阅读指定邮件
     * 
     * 下载并显示完整的邮件内容
     */
    void readMail();
    
    /**
     * @brief 删除邮件
     * 
     * 从服务器删除指定邮件
     */
    void deleteMail();
    
    /**
     * @brief 下载所有邮件（批量操作）
     */
    void downloadAllMails();

    // ========================================================================
    // 帮助和信息
    // ========================================================================
    
    /**
     * @brief 显示帮助信息
     */
    void showHelp();
    
    /**
     * @brief 显示关于信息
     */
    void showAbout();
    
    /**
     * @brief 显示欢迎界面
     */
    void showWelcome();

    // ========================================================================
    // 用户输入工具
    // ========================================================================
    
    /**
     * @brief 获取用户输入的字符串
     * 
     * @param prompt 提示信息
     * @return std::string 用户输入
     */
    std::string getUserInput(const std::string& prompt);
    
    /**
     * @brief 获取用户输入的字符串（带默认值）
     * 
     * @param prompt 提示信息
     * @param defaultValue 默认值（直接回车使用）
     * @return std::string 用户输入或默认值
     */
    std::string getUserInputWithDefault(const std::string& prompt, const std::string& defaultValue);
    
    /**
     * @brief 获取密码输入（不回显）
     * 
     * @param prompt 提示信息
     * @return std::string 密码
     * 
     * @note Linux/macOS下不回显，Windows下仍会显示（需要额外处理）
     */
    std::string getPassword(const std::string& prompt);
    
    /**
     * @brief 获取整数输入（带范围验证）
     * 
     * @param prompt 提示信息
     * @param min 最小值
     * @param max 最大值
     * @return int 用户输入的整数
     */
    int getIntInput(const std::string& prompt, int min, int max);
    
    /**
     * @brief 获取菜单选择（特殊处理0返回）
     * 
     * @param prompt 提示信息
     * @param min 最小值
     * @param max 最大值
     * @return int 用户选择
     */
    int getMenuChoice(const std::string& prompt, int min, int max);
    
    /**
     * @brief 获取多行输入
     * 
     * @param prompt 提示信息
     * @param endMarker 结束标记（默认为单独一行的"."）
     * @return std::string 多行内容
     */
    std::string getMultilineInput(const std::string& prompt, const std::string& endMarker = ".");
    
    /**
     * @brief 获取邮箱地址列表（逗号分隔）
     * 
     * @param prompt 提示信息
     * @return std::vector<std::string> 邮箱地址列表
     */
    std::vector<std::string> getEmailList(const std::string& prompt);
    
    /**
     * @brief 确认操作（y/n）
     * 
     * @param prompt 提示信息
     * @return true 用户确认（输入y或Y）
     * @return false 用户取消（输入n或N）
     */
    bool confirmAction(const std::string& prompt);

    // ========================================================================
    // 界面显示工具
    // ========================================================================
    
    /**
     * @brief 清屏
     */
    void clearScreen();
    
    /**
     * @brief 暂停（等待用户按回车）
     */
    void pause();
    
    /**
     * @brief 打印分隔线
     * 
     * @param c 分隔符字符
     * @param length 长度
     */
    void printSeparator(char c = '=', int length = 70);
    
    /**
     * @brief 打印标题头
     * 
     * @param title 标题文本
     */
    void printHeader(const std::string& title);
    
    /**
     * @brief 打印成功消息
     * 
     * @param message 消息内容
     */
    void printSuccess(const std::string& message);
    
    /**
     * @brief 打印错误消息
     * 
     * @param message 错误信息
     */
    void printError(const std::string& message);
    
    /**
     * @brief 打印提示信息
     * 
     * @param message 提示内容
     */
    void printInfo(const std::string& message);
    
    /**
     * @brief 打印警告信息
     * 
     * @param message 警告内容
     */
    void printWarning(const std::string& message);

    // ========================================================================
    // 格式化显示
    // ========================================================================
    
    /**
     * @brief 显示邮件摘要（列表项）
     * 
     * @param index 邮件序号
     * @param info 邮件信息
     */
    void displayMailSummary(int index, const Protocol::MailInfo& info);
    
    /**
     * @brief 显示完整邮件内容
     * 
     * @param mail 邮件内容
     */
    void displayMailContent(const Protocol::MailContent& mail);
    
    /**
     * @brief 显示账户信息卡片
     * 
     * @param account 账户配置
     * @param isDefault 是否为默认账户
     * @param index 序号
     */
    void displayAccountCard(const AccountConfig& account, bool isDefault, int index);
    
    /**
     * @brief 显示进度条
     * 
     * @param current 当前进度
     * @param total 总数
     * @param prefix 前缀文本
     */
    void displayProgress(int current, int total, const std::string& prefix = "进度");

    // ========================================================================
    // 工具方法
    // ========================================================================
    
    /**
     * @brief 检查是否有配置的账户
     * 
     * @return true 有账户
     * @return false 无账户，需要先配置
     */
    bool checkAccountAvailable();
    
    /**
     * @brief 检查当前账户是否可用
     * 
     * @return true 当前账户有效
     * @return false 当前账户无效
     */
    bool checkCurrentAccountValid();
    
    /**
     * @brief 初始化客户端（加载配置等）
     * 
     * @return true 初始化成功
     * @return false 初始化失败
     */
    bool initialize();
    
    /**
     * @brief 保存配置
     */
    void saveConfig();
    
    /**
     * @brief 验证邮箱地址格式
     * 
     * @param email 邮箱地址
     * @return true 格式有效
     * @return false 格式无效
     */
    bool validateEmail(const std::string& email);
    
    /**
     * @brief 格式化邮件大小
     * 
     * @param bytes 字节数
     * @return std::string 格式化后的大小（如"1.2 KB"）
     */
    std::string formatFileSize(long bytes);
    
    /**
     * @brief 截断字符串（过长时添加省略号）
     * 
     * @param str 输入字符串
     * @param maxLength 最大长度
     * @return std::string 截断后的字符串
     */
    std::string truncateString(const std::string& str, size_t maxLength);
    
    /**
     * @brief 居中对齐文本
     * 
     * @param text 文本内容
     * @param width 总宽度
     * @return std::string 居中后的文本
     */
    std::string centerText(const std::string& text, int width);

    // ========================================================================
    // 成员变量
    // ========================================================================
    
    ConfigManager m_config;              ///< 配置管理器
    AccountConfig* m_currentAccount;     ///< 当前使用的账户
    bool m_running;                      ///< 运行状态标志
    
    // 邮件列表缓存（避免重复拉取）
    std::vector<Protocol::MailInfo> m_mailListCache;     ///< 邮件列表缓存
    bool m_mailListCached;                               ///< 缓存是否有效
};

#endif // EMAIL_CLIENT_H

