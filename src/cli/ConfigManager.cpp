/**
 * @file ConfigManager.cpp
 * @brief 邮件客户端配置管理器实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "cli/ConfigManager.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <sys/stat.h>
#include <iostream>

#ifdef _WIN32
    #include <direct.h>
    #define mkdir(path, mode) _mkdir(path)
#endif

// ============================================================================
// 构造和析构
// ============================================================================

ConfigManager::ConfigManager()
    : m_defaultEmail("")
    , m_lastError("")
{
}

ConfigManager::~ConfigManager() {
}

// ============================================================================
// 配置文件管理
// ============================================================================

bool ConfigManager::loadConfig(const std::string& configFile) {
    std::ifstream file(configFile);
    if (!file.is_open()) {
        // 配置文件不存在，不算错误（首次使用）
        return true;
    }
    
    std::string content((std::istreambuf_iterator<char>(file)),
                        std::istreambuf_iterator<char>());
    file.close();
    
    return parseConfigFile(content);
}

bool ConfigManager::saveConfig(const std::string& configFile) {
    // 确保config目录存在
    createDirectory("config");
    
    std::ofstream file(configFile);
    if (!file.is_open()) {
        setError("无法创建配置文件: " + configFile);
        return false;
    }
    
    std::string content = generateConfigContent();
    file << content;
    file.close();
    
    return true;
}

// ============================================================================
// 配置文件解析
// ============================================================================

bool ConfigManager::parseConfigFile(const std::string& content) {
    m_accounts.clear();
    
    std::istringstream iss(content);
    std::string line;
    AccountConfig currentAccount;
    bool inAccount = false;
    
    while (std::getline(iss, line)) {
        // 去除首尾空白
        line = trim(line);
        
        // 跳过空行和注释
        if (line.empty() || line[0] == '#') {
            continue;
        }
        
        // 检查是否是账户块开始
        if (line == "[Account]") {
            if (inAccount && currentAccount.isValid()) {
                // 保存上一个账户
                currentAccount.autoConfigureSSL();
                m_accounts.push_back(currentAccount);
            }
            currentAccount = AccountConfig();
            inAccount = true;
            continue;
        }
        
        // 解析键值对
        std::string key, value;
        if (splitKeyValue(line, key, value) && inAccount) {
            if (key == "Name") {
                currentAccount.name = value;
            } else if (key == "Email") {
                currentAccount.email = value;
            } else if (key == "Password") {
                currentAccount.password = deobfuscatePassword(value);
            } else if (key == "SMTPServer") {
                currentAccount.smtpServer = value;
            } else if (key == "SMTPPort") {
                try {
                    currentAccount.smtpPort = std::stoi(value);
                } catch (...) {
                    currentAccount.smtpPort = 587;
                }
            } else if (key == "POP3Server") {
                currentAccount.pop3Server = value;
            } else if (key == "POP3Port") {
                try {
                    currentAccount.pop3Port = std::stoi(value);
                } catch (...) {
                    currentAccount.pop3Port = 995;
                }
            } else if (key == "Default" && value == "true") {
                currentAccount.isDefault = true;
                m_defaultEmail = currentAccount.email;
            }
        }
    }
    
    // 保存最后一个账户
    if (inAccount && currentAccount.isValid()) {
        currentAccount.autoConfigureSSL();
        m_accounts.push_back(currentAccount);
    }
    
    // 如果没有默认账户但有账户存在，设置第一个为默认
    if (m_defaultEmail.empty() && !m_accounts.empty()) {
        m_defaultEmail = m_accounts[0].email;
    }
    
    return true;
}

std::string ConfigManager::generateConfigContent() const {
    std::ostringstream oss;
    
    oss << "# 邮箱配置文件\n";
    oss << "# 自动生成，请勿手动编辑\n";
    oss << "# 生成时间: " << __DATE__ << " " << __TIME__ << "\n\n";
    
    for (const auto& account : m_accounts) {
        oss << "[Account]\n";
        oss << "Name=" << account.name << "\n";
        oss << "Email=" << account.email << "\n";
        oss << "Password=" << obfuscatePassword(account.password) << "\n";
        oss << "SMTPServer=" << account.smtpServer << "\n";
        oss << "SMTPPort=" << account.smtpPort << "\n";
        oss << "POP3Server=" << account.pop3Server << "\n";
        oss << "POP3Port=" << account.pop3Port << "\n";
        
        if (account.email == m_defaultEmail) {
            oss << "Default=true\n";
        }
        
        oss << "\n";
    }
    
    return oss.str();
}

int ConfigManager::parseAccountSection(const std::vector<std::string>& lines, 
                                       int startIndex, 
                                       AccountConfig& account) {
    // 预留方法，当前使用 parseConfigFile 实现
    return -1;
}

std::string ConfigManager::trim(const std::string& str) {
    if (str.empty()) {
        return str;
    }
    
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

bool ConfigManager::splitKeyValue(const std::string& line, std::string& key, std::string& value) {
    size_t equalPos = line.find('=');
    if (equalPos == std::string::npos) {
        return false;
    }
    
    key = trim(line.substr(0, equalPos));
    value = trim(line.substr(equalPos + 1));
    
    return !key.empty();
}

// ============================================================================
// 账户管理
// ============================================================================

bool ConfigManager::addAccount(const AccountConfig& account) {
    // 验证配置有效性
    if (!account.isValid()) {
        setError("账户配置无效：缺少必要信息");
        return false;
    }
    
    // 检查邮箱是否已存在
    for (const auto& acc : m_accounts) {
        if (acc.email == account.email) {
            setError("账户已存在: " + account.email);
            return false;
        }
    }
    
    // 添加账户
    AccountConfig newAccount = account;
    newAccount.autoConfigureSSL();
    m_accounts.push_back(newAccount);
    
    // 如果是第一个账户，设为默认
    if (m_accounts.size() == 1) {
        m_defaultEmail = account.email;
    }
    
    return true;
}

bool ConfigManager::removeAccount(const std::string& email) {
    auto it = std::find_if(m_accounts.begin(), m_accounts.end(),
                          [&email](const AccountConfig& acc) {
                              return acc.email == email;
                          });
    
    if (it == m_accounts.end()) {
        setError("账户不存在: " + email);
        return false;
    }
    
    m_accounts.erase(it);
    
    // 如果删除的是默认账户，清除默认设置
    if (m_defaultEmail == email) {
        m_defaultEmail.clear();
        if (!m_accounts.empty()) {
            m_defaultEmail = m_accounts[0].email;
        }
    }
    
    return true;
}

bool ConfigManager::updateAccount(const AccountConfig& account) {
    // 验证配置有效性
    if (!account.isValid()) {
        setError("账户配置无效：缺少必要信息");
        return false;
    }
    
    // 查找账户
    for (auto& acc : m_accounts) {
        if (acc.email == account.email) {
            // 更新账户信息
            acc = account;
            acc.autoConfigureSSL();
            return true;
        }
    }
    
    setError("账户不存在: " + account.email);
    return false;
}

void ConfigManager::clearAccounts() {
    m_accounts.clear();
    m_defaultEmail.clear();
}

// ============================================================================
// 账户查询
// ============================================================================

std::vector<AccountConfig> ConfigManager::getAllAccounts() const {
    return m_accounts;
}

AccountConfig* ConfigManager::getAccount(const std::string& email) {
    for (auto& account : m_accounts) {
        if (account.email == email) {
            return &account;
        }
    }
    return nullptr;
}

AccountConfig* ConfigManager::getDefaultAccount() {
    if (m_defaultEmail.empty() && !m_accounts.empty()) {
        m_defaultEmail = m_accounts[0].email;
    }
    return getAccount(m_defaultEmail);
}

int ConfigManager::getAccountCount() const {
    return static_cast<int>(m_accounts.size());
}

bool ConfigManager::accountExists(const std::string& email) const {
    for (const auto& account : m_accounts) {
        if (account.email == email) {
            return true;
        }
    }
    return false;
}

// ============================================================================
// 默认账户设置
// ============================================================================

bool ConfigManager::setDefaultAccount(const std::string& email) {
    // 检查账户是否存在
    if (!accountExists(email)) {
        setError("账户不存在: " + email);
        return false;
    }
    
    m_defaultEmail = email;
    return true;
}

std::string ConfigManager::getDefaultEmail() const {
    return m_defaultEmail;
}

// ============================================================================
// 快速配置（预设常见邮箱）
// ============================================================================

AccountConfig ConfigManager::createQQConfig(const std::string& email, const std::string& password) {
    AccountConfig config;
    config.name = "QQ邮箱";
    config.email = email;
    config.password = password;
    config.smtpServer = "smtp.qq.com";
    config.smtpPort = 587;           // STARTTLS
    config.smtpUseSSL = true;
    config.pop3Server = "pop.qq.com";
    config.pop3Port = 995;           // SSL
    config.pop3UseSSL = true;
    return config;
}

AccountConfig ConfigManager::create163Config(const std::string& email, const std::string& password) {
    AccountConfig config;
    config.name = "163邮箱";
    config.email = email;
    config.password = password;
    config.smtpServer = "smtp.163.com";
    config.smtpPort = 465;           // SSL
    config.smtpUseSSL = true;
    config.pop3Server = "pop.163.com";
    config.pop3Port = 995;           // SSL
    config.pop3UseSSL = true;
    return config;
}

AccountConfig ConfigManager::createGmailConfig(const std::string& email, const std::string& password) {
    AccountConfig config;
    config.name = "Gmail";
    config.email = email;
    config.password = password;
    config.smtpServer = "smtp.gmail.com";
    config.smtpPort = 587;           // STARTTLS
    config.smtpUseSSL = true;
    config.pop3Server = "pop.gmail.com";
    config.pop3Port = 995;           // SSL
    config.pop3UseSSL = true;
    return config;
}

AccountConfig ConfigManager::createOutlookConfig(const std::string& email, const std::string& password) {
    AccountConfig config;
    config.name = "Outlook/Hotmail";
    config.email = email;
    config.password = password;
    config.smtpServer = "smtp.office365.com";
    config.smtpPort = 587;           // STARTTLS
    config.smtpUseSSL = true;
    config.pop3Server = "outlook.office365.com";
    config.pop3Port = 995;           // SSL
    config.pop3UseSSL = true;
    return config;
}

AccountConfig ConfigManager::createAutoConfig(const std::string& email, const std::string& password) {
    // 从邮箱地址提取域名
    size_t atPos = email.find('@');
    if (atPos == std::string::npos) {
        // 无效的邮箱地址，返回空配置
        return AccountConfig();
    }
    
    std::string domain = email.substr(atPos + 1);
    
    // 转换为小写
    std::transform(domain.begin(), domain.end(), domain.begin(), ::tolower);
    
    // 根据域名自动识别
    if (domain == "qq.com") {
        return createQQConfig(email, password);
    } else if (domain == "163.com" || domain == "126.com" || domain == "yeah.net") {
        AccountConfig config = create163Config(email, password);
        if (domain == "126.com") {
            config.name = "126邮箱";
            config.smtpServer = "smtp.126.com";
            config.pop3Server = "pop.126.com";
        } else if (domain == "yeah.net") {
            config.name = "yeah.net邮箱";
            config.smtpServer = "smtp.yeah.net";
            config.pop3Server = "pop.yeah.net";
        }
        return config;
    } else if (domain == "gmail.com") {
        return createGmailConfig(email, password);
    } else if (domain == "outlook.com" || domain == "hotmail.com" || domain == "live.com") {
        return createOutlookConfig(email, password);
    } else {
        // 未知邮箱，创建通用配置
        AccountConfig config;
        config.name = "自定义邮箱";
        config.email = email;
        config.password = password;
        config.smtpServer = "smtp." + domain;
        config.smtpPort = 587;       // 默认使用STARTTLS
        config.smtpUseSSL = true;
        config.pop3Server = "pop." + domain;
        config.pop3Port = 995;       // 默认使用SSL
        config.pop3UseSSL = true;
        return config;
    }
}

// ============================================================================
// 密码混淆（简单的XOR加密）
// ============================================================================

std::string ConfigManager::obfuscatePassword(const std::string& password) const {
    if (password.empty()) {
        return "";
    }
    
    // 简单的XOR混淆（不是真正的加密！仅用于防止直接查看）
    std::string obfuscated = password;
    
    for (size_t i = 0; i < obfuscated.length(); i++) {
        obfuscated[i] ^= XOR_KEY;
        obfuscated[i] ^= (i % 256); // 添加位置相关的混淆
    }
    
    // 转为十六进制字符串
    std::ostringstream oss;
    for (unsigned char c : obfuscated) {
        oss << std::hex << std::setw(2) << std::setfill('0') << (int)c;
    }
    
    return oss.str();
}

std::string ConfigManager::deobfuscatePassword(const std::string& obfuscated) const {
    if (obfuscated.empty()) {
        return "";
    }
    
    // 从十六进制还原
    std::string binary;
    try {
        for (size_t i = 0; i < obfuscated.length(); i += 2) {
            if (i + 1 >= obfuscated.length()) {
                break;
            }
            std::string byteString = obfuscated.substr(i, 2);
            char byte = (char)std::stoi(byteString, nullptr, 16);
            binary += byte;
        }
    } catch (...) {
        // 解析失败，返回原字符串（可能是旧格式的明文密码）
        return obfuscated;
    }
    
    // XOR解混淆
    for (size_t i = 0; i < binary.length(); i++) {
        binary[i] ^= (i % 256);     // 先解除位置相关的混淆
        binary[i] ^= XOR_KEY;       // 再解除密钥混淆
    }
    
    return binary;
}

// ============================================================================
// 文件操作辅助
// ============================================================================

bool ConfigManager::readFile(const std::string& filepath, std::string& content) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        setError("无法打开文件: " + filepath);
        return false;
    }
    
    content.assign((std::istreambuf_iterator<char>(file)),
                   std::istreambuf_iterator<char>());
    file.close();
    
    return true;
}

bool ConfigManager::writeFile(const std::string& filepath, const std::string& content) {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        setError("无法写入文件: " + filepath);
        return false;
    }
    
    file << content;
    file.close();
    
    return true;
}

bool ConfigManager::createDirectory(const std::string& dirPath) {
    struct stat info;
    
    // 检查目录是否已存在
    if (stat(dirPath.c_str(), &info) == 0) {
        if (info.st_mode & S_IFDIR) {
            return true; // 目录已存在
        } else {
            setError("路径已存在但不是目录: " + dirPath);
            return false;
        }
    }
    
    // 创建目录
    int result = mkdir(dirPath.c_str(), 0755);
    if (result != 0) {
        setError("创建目录失败: " + dirPath);
        return false;
    }
    
    return true;
}

// ============================================================================
// 错误处理
// ============================================================================

std::string ConfigManager::getLastError() const {
    return m_lastError;
}

void ConfigManager::setError(const std::string& error) {
    m_lastError = error;
    std::cerr << "[ConfigManager] 错误: " << error << std::endl;
}

