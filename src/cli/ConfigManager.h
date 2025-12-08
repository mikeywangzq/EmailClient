/**
 * @file ConfigManager.h
 * @brief 邮件客户端配置管理器
 * 
 * 负责管理用户邮箱账户配置信息，包括：
 *  - 账户信息（邮箱地址、密码等）
 *  - SMTP服务器配置
 *  - POP3服务器配置
 *  - 配置文件的读写
 *  - 多账户管理
 * 
 * 配置文件格式示例：
 * @code
 * # 邮箱配置文件
 * [Account]
 * Name=QQ邮箱
 * Email=test@qq.com
 * Password=authcode123
 * SMTPServer=smtp.qq.com
 * SMTPPort=587
 * POP3Server=pop.qq.com
 * POP3Port=995
 * Default=true
 * 
 * [Account]
 * Name=163邮箱
 * Email=test@163.com
 * Password=authcode456
 * SMTPServer=smtp.163.com
 * SMTPPort=465
 * POP3Server=pop.163.com
 * POP3Port=995
 * @endcode
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <string>
#include <vector>
#include <map>

/**
 * @struct AccountConfig
 * @brief 邮箱账户配置信息
 * 
 * 存储单个邮箱账户的完整配置信息，包括账户基本信息、
 * SMTP服务器配置和POP3服务器配置。
 */
struct AccountConfig {
    // ========================================================================
    // 账户基本信息
    // ========================================================================
    
    std::string name;           ///< 账户显示名称（如"QQ邮箱"、"工作邮箱"）
    std::string email;          ///< 邮箱地址（如"test@qq.com"）
    std::string password;       ///< 密码/授权码（建议使用授权码而非真实密码）
    
    // ========================================================================
    // SMTP配置（发送邮件）
    // ========================================================================
    
    std::string smtpServer;     ///< SMTP服务器地址（如"smtp.qq.com"）
    int smtpPort;               ///< SMTP端口号（25=明文, 465=SSL, 587=STARTTLS）
    bool smtpUseSSL;            ///< 是否使用SSL（465端口自动true，587端口使用STARTTLS）
    
    // ========================================================================
    // POP3配置（接收邮件）
    // ========================================================================
    
    std::string pop3Server;     ///< POP3服务器地址（如"pop.qq.com"）
    int pop3Port;               ///< POP3端口号（110=明文, 995=SSL）
    bool pop3UseSSL;            ///< 是否使用SSL（995端口自动true）
    
    // ========================================================================
    // 其他选项
    // ========================================================================
    
    bool isDefault;             ///< 是否为默认账户
    
    /**
     * @brief 默认构造函数
     * 
     * 初始化为默认值：SMTP使用587端口（STARTTLS），POP3使用995端口（SSL）
     */
    AccountConfig()
        : name("")
        , email("")
        , password("")
        , smtpServer("")
        , smtpPort(587)
        , smtpUseSSL(true)
        , pop3Server("")
        , pop3Port(995)
        , pop3UseSSL(true)
        , isDefault(false)
    {}
    
    /**
     * @brief 验证配置是否有效
     * 
     * @return true 配置有效
     * @return false 配置无效（缺少必要信息）
     */
    bool isValid() const {
        return !email.empty() && !password.empty() &&
               !smtpServer.empty() && smtpPort > 0 &&
               !pop3Server.empty() && pop3Port > 0;
    }
    
    /**
     * @brief 自动根据端口设置SSL选项
     */
    void autoConfigureSSL() {
        // SMTP端口自动配置
        if (smtpPort == 465) {
            smtpUseSSL = true;  // 465端口：直接SSL
        } else if (smtpPort == 587) {
            smtpUseSSL = true;  // 587端口：STARTTLS
        } else if (smtpPort == 25) {
            smtpUseSSL = false; // 25端口：明文
        }
        
        // POP3端口自动配置
        if (pop3Port == 995) {
            pop3UseSSL = true;  // 995端口：SSL
        } else if (pop3Port == 110) {
            pop3UseSSL = false; // 110端口：明文
        }
    }
};

/**
 * @class ConfigManager
 * @brief 配置管理器类
 * 
 * 负责管理邮件客户端的配置信息，包括：
 *  - 多账户管理
 *  - 配置文件的读写
 *  - 默认账户设置
 *  - 预设配置生成
 * 
 * 使用示例：
 * @code
 * // 加载配置
 * ConfigManager config;
 * if (config.loadConfig()) {
 *     // 获取默认账户
 *     AccountConfig* account = config.getDefaultAccount();
 *     if (account) {
 *         std::cout << "使用账户: " << account->email << std::endl;
 *     }
 * }
 * 
 * // 添加新账户
 * AccountConfig newAccount = ConfigManager::createQQConfig("test@qq.com", "authcode");
 * config.addAccount(newAccount);
 * config.saveConfig();
 * @endcode
 */
class ConfigManager {
public:
    /**
     * @brief 默认构造函数
     */
    ConfigManager();
    
    /**
     * @brief 析构函数
     */
    ~ConfigManager();

    // ========================================================================
    // 配置文件管理
    // ========================================================================
    
    /**
     * @brief 从文件加载配置
     * 
     * @param configFile 配置文件路径（默认：config/email_config.txt）
     * @return true 加载成功
     * @return false 加载失败（文件不存在或格式错误）
     * 
     * @note 配置文件使用INI格式，支持[Account]分段
     */
    bool loadConfig(const std::string& configFile = "config/email_config.txt");
    
    /**
     * @brief 保存配置到文件
     * 
     * @param configFile 配置文件路径（默认：config/email_config.txt）
     * @return true 保存成功
     * @return false 保存失败
     * 
     * @note 会自动创建目录和文件
     */
    bool saveConfig(const std::string& configFile = "config/email_config.txt");

    // ========================================================================
    // 账户管理
    // ========================================================================
    
    /**
     * @brief 添加新账户
     * 
     * @param account 账户配置信息
     * @return true 添加成功
     * @return false 添加失败（邮箱地址已存在或配置无效）
     */
    bool addAccount(const AccountConfig& account);
    
    /**
     * @brief 删除账户
     * 
     * @param email 要删除的邮箱地址
     * @return true 删除成功
     * @return false 删除失败（账户不存在）
     */
    bool removeAccount(const std::string& email);
    
    /**
     * @brief 更新账户配置
     * 
     * @param account 新的账户配置（根据email匹配）
     * @return true 更新成功
     * @return false 更新失败（账户不存在）
     */
    bool updateAccount(const AccountConfig& account);
    
    /**
     * @brief 清空所有账户
     */
    void clearAccounts();

    // ========================================================================
    // 账户查询
    // ========================================================================
    
    /**
     * @brief 获取所有账户
     * 
     * @return std::vector<AccountConfig> 账户列表
     */
    std::vector<AccountConfig> getAllAccounts() const;
    
    /**
     * @brief 根据邮箱地址获取账户
     * 
     * @param email 邮箱地址
     * @return AccountConfig* 账户指针，不存在返回nullptr
     */
    AccountConfig* getAccount(const std::string& email);
    
    /**
     * @brief 获取默认账户
     * 
     * @return AccountConfig* 默认账户指针，不存在返回nullptr
     */
    AccountConfig* getDefaultAccount();
    
    /**
     * @brief 获取账户数量
     * 
     * @return int 账户总数
     */
    int getAccountCount() const;
    
    /**
     * @brief 检查邮箱是否已存在
     * 
     * @param email 邮箱地址
     * @return true 已存在
     * @return false 不存在
     */
    bool accountExists(const std::string& email) const;

    // ========================================================================
    // 默认账户设置
    // ========================================================================
    
    /**
     * @brief 设置默认账户
     * 
     * @param email 要设置为默认的邮箱地址
     * @return true 设置成功
     * @return false 设置失败（账户不存在）
     */
    bool setDefaultAccount(const std::string& email);
    
    /**
     * @brief 获取默认账户的邮箱地址
     * 
     * @return std::string 默认邮箱地址
     */
    std::string getDefaultEmail() const;

    // ========================================================================
    // 快速配置（预设常见邮箱）
    // ========================================================================
    
    /**
     * @brief 创建QQ邮箱配置
     * 
     * @param email QQ邮箱地址（如"123456@qq.com"）
     * @param password 授权码
     * @return AccountConfig 预配置的QQ邮箱账户
     * 
     * 自动配置：
     *  - SMTP: smtp.qq.com:587 (STARTTLS)
     *  - POP3: pop.qq.com:995 (SSL)
     */
    static AccountConfig createQQConfig(const std::string& email, const std::string& password);
    
    /**
     * @brief 创建163邮箱配置
     * 
     * @param email 163邮箱地址（如"test@163.com"）
     * @param password 授权码
     * @return AccountConfig 预配置的163邮箱账户
     * 
     * 自动配置：
     *  - SMTP: smtp.163.com:465 (SSL)
     *  - POP3: pop.163.com:995 (SSL)
     */
    static AccountConfig create163Config(const std::string& email, const std::string& password);
    
    /**
     * @brief 创建Gmail配置
     * 
     * @param email Gmail地址（如"test@gmail.com"）
     * @param password 应用专用密码
     * @return AccountConfig 预配置的Gmail账户
     * 
     * 自动配置：
     *  - SMTP: smtp.gmail.com:587 (STARTTLS)
     *  - POP3: pop.gmail.com:995 (SSL)
     */
    static AccountConfig createGmailConfig(const std::string& email, const std::string& password);
    
    /**
     * @brief 创建Outlook/Hotmail配置
     * 
     * @param email Outlook邮箱地址（如"test@outlook.com"或"test@hotmail.com"）
     * @param password 密码
     * @return AccountConfig 预配置的Outlook账户
     * 
     * 自动配置：
     *  - SMTP: smtp.office365.com:587 (STARTTLS)
     *  - POP3: outlook.office365.com:995 (SSL)
     */
    static AccountConfig createOutlookConfig(const std::string& email, const std::string& password);
    
    /**
     * @brief 根据邮箱地址自动创建配置
     * 
     * @param email 邮箱地址
     * @param password 密码/授权码
     * @return AccountConfig 自动识别并配置的账户
     * 
     * 根据邮箱后缀自动识别服务商：
     *  - @qq.com -> QQ邮箱
     *  - @163.com, @126.com -> 网易邮箱
     *  - @gmail.com -> Gmail
     *  - @outlook.com, @hotmail.com -> Outlook
     */
    static AccountConfig createAutoConfig(const std::string& email, const std::string& password);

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
    // 配置文件解析
    // ========================================================================
    
    /**
     * @brief 解析配置文件内容
     * 
     * @param content 配置文件内容字符串
     * @return true 解析成功
     * @return false 解析失败
     */
    bool parseConfigFile(const std::string& content);
    
    /**
     * @brief 生成配置文件内容
     * 
     * @return std::string 配置文件内容字符串
     */
    std::string generateConfigContent() const;
    
    /**
     * @brief 解析单个账户配置段
     * 
     * @param lines 配置行列表
     * @param startIndex 开始索引
     * @param account 输出的账户配置
     * @return int 解析结束的索引，-1表示解析失败
     */
    int parseAccountSection(const std::vector<std::string>& lines, 
                           int startIndex, 
                           AccountConfig& account);
    
    /**
     * @brief 去除字符串首尾空白
     * 
     * @param str 输入字符串
     * @return std::string 去除空白后的字符串
     */
    static std::string trim(const std::string& str);
    
    /**
     * @brief 分割字符串（按'='分割键值对）
     * 
     * @param line 输入行
     * @param key 输出的键
     * @param value 输出的值
     * @return true 分割成功
     * @return false 分割失败
     */
    static bool splitKeyValue(const std::string& line, std::string& key, std::string& value);

    // ========================================================================
    // 密码混淆（简单的XOR加密）
    // ========================================================================
    
    /**
     * @brief 混淆密码（简单加密）
     * 
     * @param password 明文密码
     * @return std::string Base64编码的混淆密码
     * 
     * @note 这不是真正的加密，仅用于防止直接读取配置文件看到密码
     * @note 生产环境建议使用更安全的加密方式
     */
    std::string obfuscatePassword(const std::string& password) const;
    
    /**
     * @brief 解混淆密码（简单解密）
     * 
     * @param obfuscated Base64编码的混淆密码
     * @return std::string 明文密码
     */
    std::string deobfuscatePassword(const std::string& obfuscated) const;

    // ========================================================================
    // 文件操作辅助
    // ========================================================================
    
    /**
     * @brief 读取文件内容
     * 
     * @param filepath 文件路径
     * @param content 输出的文件内容
     * @return true 读取成功
     * @return false 读取失败
     */
    bool readFile(const std::string& filepath, std::string& content);
    
    /**
     * @brief 写入文件内容
     * 
     * @param filepath 文件路径
     * @param content 要写入的内容
     * @return true 写入成功
     * @return false 写入失败
     */
    bool writeFile(const std::string& filepath, const std::string& content);
    
    /**
     * @brief 创建目录（如果不存在）
     * 
     * @param dirPath 目录路径
     * @return true 创建成功或已存在
     * @return false 创建失败
     */
    bool createDirectory(const std::string& dirPath);

    // ========================================================================
    // 错误处理辅助
    // ========================================================================
    
    /**
     * @brief 设置错误信息
     * 
     * @param error 错误描述
     */
    void setError(const std::string& error);

    // ========================================================================
    // 成员变量
    // ========================================================================
    
    std::vector<AccountConfig> m_accounts;  ///< 账户列表
    std::string m_defaultEmail;             ///< 默认账户的邮箱地址
    std::string m_lastError;                ///< 最后的错误信息
    
    static const char XOR_KEY = 0x42;       ///< 密码混淆使用的XOR密钥
};

#endif // CONFIG_MANAGER_H

