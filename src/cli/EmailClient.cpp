/**
 * @file EmailClient.cpp
 * @brief 邮件客户端命令行交互界面实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "cli/EmailClient.h"
#include <iostream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <algorithm>
#include <cctype>

#ifdef _WIN32
    #include <conio.h>
    #define CLEAR_SCREEN "cls"
#else
    #include <termios.h>
    #include <unistd.h>
    #define CLEAR_SCREEN "clear"
#endif

// ============================================================================
// 构造和析构
// ============================================================================

EmailClient::EmailClient()
    : m_currentAccount(nullptr)
    , m_running(true)
    , m_mailListCached(false)
{
    initialize();
}

EmailClient::~EmailClient() {
    // 保存配置
    saveConfig();
}

// ============================================================================
// 初始化
// ============================================================================

bool EmailClient::initialize() {
    // 加载配置
    if (!m_config.loadConfig()) {
        printError("加载配置失败: " + m_config.getLastError());
        return false;
    }
    
    // 获取默认账户
    m_currentAccount = m_config.getDefaultAccount();
    
    return true;
}

void EmailClient::saveConfig() {
    if (!m_config.saveConfig()) {
        printError("保存配置失败: " + m_config.getLastError());
    }
}

// ============================================================================
// 主运行循环
// ============================================================================

void EmailClient::run() {
    showWelcome();
    
    // 如果没有账户，引导用户添加
    if (m_config.getAccountCount() == 0) {
        printInfo("您还没有配置邮箱账户，请先添加账户。");
        pause();
        handleAccountMenu();
    }
    
    // 主循环
    while (m_running) {
        clearScreen();
        showMainMenu();
        handleMainMenu();
    }
    
    clearScreen();
    printSeparator('=');
    std::cout << centerText("感谢使用邮件客户端！", 70) << std::endl;
    printSeparator('=');
}

// ============================================================================
// 主菜单
// ============================================================================

void EmailClient::showMainMenu() {
    printHeader("邮件客户端 - 主菜单");
    
    // 显示当前账户信息
    if (m_currentAccount) {
        std::cout << "  当前账户: " << m_currentAccount->name 
                  << " <" << m_currentAccount->email << ">" << std::endl;
    } else {
        std::cout << "  当前账户: [未选择]" << std::endl;
    }
    std::cout << std::endl;
    
    printSeparator('-');
    std::cout << "  1. 发送邮件 📧" << std::endl;
    std::cout << "  2. 接收邮件 📬" << std::endl;
    std::cout << "  3. 账户管理 👤" << std::endl;
    std::cout << "  4. 帮助信息 ❓" << std::endl;
    std::cout << "  0. 退出程序 🚪" << std::endl;
    printSeparator('-');
    std::cout << std::endl;
}

void EmailClient::handleMainMenu() {
    int choice = getMenuChoice("请选择操作", 0, 4);
    
    switch (choice) {
        case 1:
            if (checkCurrentAccountValid()) {
                showSendMailMenu();
            }
            break;
        case 2:
            if (checkCurrentAccountValid()) {
                handleReceiveMenu();
            }
            break;
        case 3:
            handleAccountMenu();
            break;
        case 4:
            showHelp();
            pause();
            break;
        case 0:
            if (confirmAction("确定要退出吗？")) {
                m_running = false;
            }
            break;
    }
}

// ============================================================================
// 账户管理菜单
// ============================================================================

void EmailClient::showAccountMenu() {
    printHeader("账户管理");
    
    std::cout << "  当前共有 " << m_config.getAccountCount() << " 个账户" << std::endl;
    std::cout << std::endl;
    
    printSeparator('-');
    std::cout << "  1. 添加新账户" << std::endl;
    std::cout << "  2. 查看账户列表" << std::endl;
    std::cout << "  3. 切换当前账户" << std::endl;
    std::cout << "  4. 删除账户" << std::endl;
    std::cout << "  0. 返回主菜单" << std::endl;
    printSeparator('-');
    std::cout << std::endl;
}

void EmailClient::handleAccountMenu() {
    while (true) {
        clearScreen();
        showAccountMenu();
        
        int choice = getMenuChoice("请选择操作", 0, 4);
        
        switch (choice) {
            case 1:
                addNewAccount();
                pause();
                break;
            case 2:
                listAccounts();
                pause();
                break;
            case 3:
                switchAccount();
                pause();
                break;
            case 4:
                removeAccount();
                pause();
                break;
            case 0:
                return;
        }
    }
}

void EmailClient::addNewAccount() {
    clearScreen();
    printHeader("添加新账户");
    
    std::cout << "请选择配置方式：" << std::endl;
    std::cout << "  1. 快速配置（自动识别常见邮箱）" << std::endl;
    std::cout << "  2. 手动配置（自定义服务器）" << std::endl;
    std::cout << "  0. 取消" << std::endl;
    std::cout << std::endl;
    
    int choice = getMenuChoice("请选择", 0, 2);
    
    switch (choice) {
        case 1:
            addAccountQuickSetup();
            break;
        case 2:
            addAccountManualSetup();
            break;
        case 0:
            return;
    }
}

void EmailClient::addAccountQuickSetup() {
    clearScreen();
    printHeader("快速配置账户");
    
    printInfo("支持自动配置：QQ、163、126、Gmail、Outlook等");
    std::cout << std::endl;
    
    // 获取邮箱地址
    std::string email;
    while (true) {
        email = getUserInput("邮箱地址: ");
        if (validateEmail(email)) {
            break;
        }
        printError("邮箱格式无效，请重新输入");
    }
    
    // 检查是否已存在
    if (m_config.accountExists(email)) {
        printError("该邮箱账户已存在！");
        return;
    }
    
    // 获取密码
    std::string password = getPassword("密码/授权码: ");
    if (password.empty()) {
        printError("密码不能为空");
        return;
    }
    
    // 自动创建配置
    AccountConfig account = ConfigManager::createAutoConfig(email, password);
    
    // 获取账户名称
    std::string name = getUserInputWithDefault("账户名称", account.name);
    if (!name.empty()) {
        account.name = name;
    }
    
    // 显示配置信息
    std::cout << std::endl;
    printInfo("自动配置信息：");
    std::cout << "  SMTP: " << account.smtpServer << ":" << account.smtpPort << std::endl;
    std::cout << "  POP3: " << account.pop3Server << ":" << account.pop3Port << std::endl;
    std::cout << std::endl;
    
    // 确认添加
    if (!confirmAction("确认添加此账户？")) {
        printInfo("已取消");
        return;
    }
    
    // 添加账户
    if (m_config.addAccount(account)) {
        printSuccess("账户添加成功！");
        
        // 如果是第一个账户，设为当前账户
        if (m_config.getAccountCount() == 1) {
            m_currentAccount = m_config.getAccount(email);
            printInfo("已自动设置为当前账户");
        }
        
        saveConfig();
    } else {
        printError("添加账户失败: " + m_config.getLastError());
    }
}

void EmailClient::addAccountManualSetup() {
    clearScreen();
    printHeader("手动配置账户");
    
    AccountConfig account;
    
    // 账户名称
    account.name = getUserInput("账户名称: ");
    
    // 邮箱地址
    while (true) {
        account.email = getUserInput("邮箱地址: ");
        if (validateEmail(account.email)) {
            break;
        }
        printError("邮箱格式无效，请重新输入");
    }
    
    // 检查是否已存在
    if (m_config.accountExists(account.email)) {
        printError("该邮箱账户已存在！");
        return;
    }
    
    // 密码
    account.password = getPassword("密码/授权码: ");
    
    // SMTP配置
    std::cout << std::endl;
    printInfo("SMTP服务器配置（发送邮件）");
    account.smtpServer = getUserInput("SMTP服务器: ");
    account.smtpPort = getIntInput("SMTP端口 (25/465/587): ", 1, 65535);
    
    // POP3配置
    std::cout << std::endl;
    printInfo("POP3服务器配置（接收邮件）");
    account.pop3Server = getUserInput("POP3服务器: ");
    account.pop3Port = getIntInput("POP3端口 (110/995): ", 1, 65535);
    
    // 自动配置SSL
    account.autoConfigureSSL();
    
    // 确认添加
    std::cout << std::endl;
    if (!confirmAction("确认添加此账户？")) {
        printInfo("已取消");
        return;
    }
    
    // 添加账户
    if (m_config.addAccount(account)) {
        printSuccess("账户添加成功！");
        
        if (m_config.getAccountCount() == 1) {
            m_currentAccount = m_config.getAccount(account.email);
            printInfo("已自动设置为当前账户");
        }
        
        saveConfig();
    } else {
        printError("添加账户失败: " + m_config.getLastError());
    }
}

void EmailClient::listAccounts() {
    clearScreen();
    printHeader("账户列表");
    
    if (m_config.getAccountCount() == 0) {
        printInfo("还没有配置任何账户");
        return;
    }
    
    auto accounts = m_config.getAllAccounts();
    std::string defaultEmail = m_config.getDefaultEmail();
    
    int index = 1;
    for (const auto& account : accounts) {
        bool isDefault = (account.email == defaultEmail);
        displayAccountCard(account, isDefault, index++);
        std::cout << std::endl;
    }
}

void EmailClient::switchAccount() {
    clearScreen();
    printHeader("切换账户");
    
    if (m_config.getAccountCount() == 0) {
        printError("还没有配置任何账户");
        return;
    }
    
    // 显示账户列表
    auto accounts = m_config.getAllAccounts();
    for (size_t i = 0; i < accounts.size(); i++) {
        std::cout << "  " << (i + 1) << ". " << accounts[i].name 
                  << " <" << accounts[i].email << ">" << std::endl;
    }
    std::cout << std::endl;
    
    int choice = getMenuChoice("请选择账户", 0, accounts.size());
    if (choice == 0) {
        return;
    }
    
    const auto& selectedAccount = accounts[choice - 1];
    if (m_config.setDefaultAccount(selectedAccount.email)) {
        m_currentAccount = m_config.getAccount(selectedAccount.email);
        printSuccess("已切换到账户: " + selectedAccount.email);
        saveConfig();
    } else {
        printError("切换失败: " + m_config.getLastError());
    }
}

void EmailClient::removeAccount() {
    clearScreen();
    printHeader("删除账户");
    
    if (m_config.getAccountCount() == 0) {
        printError("还没有配置任何账户");
        return;
    }
    
    // 显示账户列表
    auto accounts = m_config.getAllAccounts();
    for (size_t i = 0; i < accounts.size(); i++) {
        std::cout << "  " << (i + 1) << ". " << accounts[i].name 
                  << " <" << accounts[i].email << ">" << std::endl;
    }
    std::cout << std::endl;
    
    int choice = getMenuChoice("请选择要删除的账户", 0, accounts.size());
    if (choice == 0) {
        return;
    }
    
    const auto& selectedAccount = accounts[choice - 1];
    
    printWarning("警告：删除账户后将无法恢复！");
    if (!confirmAction("确定要删除账户 " + selectedAccount.email + " 吗？")) {
        printInfo("已取消");
        return;
    }
    
    if (m_config.removeAccount(selectedAccount.email)) {
        printSuccess("账户删除成功");
        
        // 如果删除的是当前账户，更新当前账户
        if (m_currentAccount && m_currentAccount->email == selectedAccount.email) {
            m_currentAccount = m_config.getDefaultAccount();
        }
        
        saveConfig();
    } else {
        printError("删除失败: " + m_config.getLastError());
    }
}

// ============================================================================
// 发送邮件菜单
// ============================================================================

void EmailClient::showSendMailMenu() {
    clearScreen();
    printHeader("发送邮件");
    
    printSeparator('-');
    std::cout << "  1. 快速发送（单个收件人）" << std::endl;
    std::cout << "  2. 详细发送（多个收件人、抄送等）" << std::endl;
    std::cout << "  0. 返回" << std::endl;
    printSeparator('-');
    std::cout << std::endl;
    
    int choice = getMenuChoice("请选择", 0, 2);
    
    switch (choice) {
        case 1:
            sendQuickMail();
            pause();
            break;
        case 2:
            sendMail();
            pause();
            break;
        case 0:
            return;
    }
}

void EmailClient::sendQuickMail() {
    clearScreen();
    printHeader("快速发送邮件");
    
    // 获取收件人
    std::string recipient = getUserInput("收件人: ");
    if (!validateEmail(recipient)) {
        printError("收件人邮箱格式无效");
        return;
    }
    
    // 获取主题
    std::string subject = getUserInput("主题: ");
    if (subject.empty()) {
        printWarning("主题为空");
    }
    
    // 获取正文
    std::string body = getMultilineInput("正文（单独一行输入.结束）");
    
    // 确认发送
    std::cout << std::endl;
    printInfo("邮件信息：");
    std::cout << "  收件人: " << recipient << std::endl;
    std::cout << "  主题: " << subject << std::endl;
    std::cout << "  正文: " << body.substr(0, 50) 
              << (body.length() > 50 ? "..." : "") << std::endl;
    std::cout << std::endl;
    
    if (!confirmAction("确认发送？")) {
        printInfo("已取消");
        return;
    }
    
    // 发送邮件
    printInfo("正在连接SMTP服务器...");
    
    Protocol::SMTPClient smtp;
    if (!smtp.connect(m_currentAccount->smtpServer, m_currentAccount->smtpPort)) {
        printError("连接失败: " + smtp.getLastError());
        return;
    }
    
    printInfo("正在认证...");
    if (!smtp.authenticate(m_currentAccount->email, m_currentAccount->password)) {
        printError("认证失败: " + smtp.getLastError());
        smtp.disconnect();
        return;
    }
    
    printInfo("正在发送邮件...");
    smtp.setSender(m_currentAccount->email, m_currentAccount->name);
    smtp.addRecipient(recipient);
    smtp.setSubject(subject);
    smtp.setContent(body);
    
    if (smtp.sendMail()) {
        printSuccess("邮件发送成功！");
    } else {
        printError("发送失败: " + smtp.getLastError());
    }
    
    smtp.disconnect();
}

void EmailClient::sendMail() {
    clearScreen();
    printHeader("详细发送邮件");
    
    printInfo("此功能将在后续版本中实现");
    printInfo("当前请使用快速发送功能");
}

// ============================================================================
// 接收邮件菜单
// ============================================================================

void EmailClient::showReceiveMenu() {
    printHeader("接收邮件");
    
    printSeparator('-');
    std::cout << "  1. 查看邮件列表" << std::endl;
    std::cout << "  2. 阅读邮件" << std::endl;
    std::cout << "  3. 删除邮件" << std::endl;
    std::cout << "  4. 刷新列表" << std::endl;
    std::cout << "  0. 返回" << std::endl;
    printSeparator('-');
    std::cout << std::endl;
}

void EmailClient::handleReceiveMenu() {
    while (true) {
        clearScreen();
        showReceiveMenu();
        
        int choice = getMenuChoice("请选择操作", 0, 4);
        
        switch (choice) {
            case 1:
                listMails();
                pause();
                break;
            case 2:
                readMail();
                pause();
                break;
            case 3:
                deleteMail();
                pause();
                break;
            case 4:
                m_mailListCached = false;
                printInfo("缓存已清除");
                pause();
                break;
            case 0:
                return;
        }
    }
}

void EmailClient::listMails() {
    clearScreen();
    printHeader("邮件列表");
    
    printInfo("此功能将在后续版本中实现");
}

void EmailClient::readMail() {
    clearScreen();
    printHeader("阅读邮件");
    
    printInfo("此功能将在后续版本中实现");
}

void EmailClient::deleteMail() {
    clearScreen();
    printHeader("删除邮件");
    
    printInfo("此功能将在后续版本中实现");
}

void EmailClient::downloadAllMails() {
    printInfo("批量下载功能将在后续版本中实现");
}

// ============================================================================
// 帮助和信息
// ============================================================================

void EmailClient::showHelp() {
    clearScreen();
    printHeader("帮助信息");
    
    std::cout << "📧 邮件客户端使用指南" << std::endl;
    std::cout << std::endl;
    
    std::cout << "1. 首次使用" << std::endl;
    std::cout << "   - 进入[账户管理] -> [添加新账户]" << std::endl;
    std::cout << "   - 选择快速配置，输入邮箱和授权码" << std::endl;
    std::cout << "   - 系统会自动识别邮箱类型并配置" << std::endl;
    std::cout << std::endl;
    
    std::cout << "2. 发送邮件" << std::endl;
    std::cout << "   - 选择[发送邮件] -> [快速发送]" << std::endl;
    std::cout << "   - 输入收件人、主题和正文" << std::endl;
    std::cout << "   - 正文支持多行，输入单独一行的.结束" << std::endl;
    std::cout << std::endl;
    
    std::cout << "3. 接收邮件" << std::endl;
    std::cout << "   - 选择[接收邮件] -> [查看邮件列表]" << std::endl;
    std::cout << "   - 选择邮件编号进行阅读" << std::endl;
    std::cout << std::endl;
    
    std::cout << "4. 常见问题" << std::endl;
    std::cout << "   Q: 什么是授权码？" << std::endl;
    std::cout << "   A: 授权码是邮箱提供的用于第三方客户端登录的密码" << std::endl;
    std::cout << "      需要在邮箱设置中开启SMTP/POP3服务并获取" << std::endl;
    std::cout << std::endl;
    
    std::cout << "   Q: 支持哪些邮箱？" << std::endl;
    std::cout << "   A: QQ、163、126、Gmail、Outlook等主流邮箱" << std::endl;
    std::cout << std::endl;
}

void EmailClient::showAbout() {
    clearScreen();
    printHeader("关于");
    
    std::cout << "邮件客户端 v0.7.0" << std::endl;
    std::cout << std::endl;
    std::cout << "功能特性：" << std::endl;
    std::cout << "  ✓ 支持SSL/TLS加密" << std::endl;
    std::cout << "  ✓ 多账户管理" << std::endl;
    std::cout << "  ✓ SMTP发送" << std::endl;
    std::cout << "  ✓ POP3接收" << std::endl;
    std::cout << "  ✓ MIME解析" << std::endl;
    std::cout << std::endl;
}

void EmailClient::showWelcome() {
    clearScreen();
    printSeparator('=');
    std::cout << centerText("欢迎使用邮件客户端", 70) << std::endl;
    std::cout << centerText("Email Client v0.7.0", 70) << std::endl;
    printSeparator('=');
    std::cout << std::endl;
    
    if (m_config.getAccountCount() > 0) {
        printSuccess("已加载 " + std::to_string(m_config.getAccountCount()) + " 个账户");
    }
    
    pause();
}

// ============================================================================
// 用户输入工具
// ============================================================================

std::string EmailClient::getUserInput(const std::string& prompt) {
    std::cout << prompt;
    std::string input;
    std::getline(std::cin, input);
    return input;
}

std::string EmailClient::getUserInputWithDefault(const std::string& prompt, const std::string& defaultValue) {
    std::cout << prompt << " [" << defaultValue << "]: ";
    std::string input;
    std::getline(std::cin, input);
    return input.empty() ? defaultValue : input;
}

std::string EmailClient::getPassword(const std::string& prompt) {
    std::cout << prompt;
    std::string password;
    
#ifdef _WIN32
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == '\b' || ch == 127) {  // Backspace
            if (!password.empty()) {
                password.pop_back();
                std::cout << "\b \b";
            }
        } else if (ch >= 32 && ch <= 126) {  // Printable characters
            password += ch;
            std::cout << '*';
        }
    }
    std::cout << std::endl;
#else
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    std::getline(std::cin, password);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    std::cout << std::endl;
#endif
    
    return password;
}

int EmailClient::getIntInput(const std::string& prompt, int min, int max) {
    while (true) {
        std::cout << prompt;
        int value;
        std::cin >> value;
        
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            printError("输入无效，请输入数字");
            continue;
        }
        
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        
        if (value < min || value > max) {
            printError("输入超出范围 (" + std::to_string(min) + "-" + std::to_string(max) + ")");
            continue;
        }
        
        return value;
    }
}

int EmailClient::getMenuChoice(const std::string& prompt, int min, int max) {
    return getIntInput(prompt + " (" + std::to_string(min) + "-" + std::to_string(max) + "): ", min, max);
}

std::string EmailClient::getMultilineInput(const std::string& prompt, const std::string& endMarker) {
    std::cout << prompt << std::endl;
    std::ostringstream oss;
    std::string line;
    
    while (true) {
        std::getline(std::cin, line);
        if (line == endMarker) {
            break;
        }
        if (oss.tellp() > 0) {
            oss << "\n";
        }
        oss << line;
    }
    
    return oss.str();
}

std::vector<std::string> EmailClient::getEmailList(const std::string& prompt) {
    std::string input = getUserInput(prompt);
    std::vector<std::string> emails;
    
    std::istringstream iss(input);
    std::string email;
    
    while (std::getline(iss, email, ',')) {
        // 去除首尾空白
        email.erase(0, email.find_first_not_of(" \t\r\n"));
        email.erase(email.find_last_not_of(" \t\r\n") + 1);
        
        if (!email.empty()) {
            emails.push_back(email);
        }
    }
    
    return emails;
}

bool EmailClient::confirmAction(const std::string& prompt) {
    std::cout << prompt << " (y/n): ";
    std::string input;
    std::getline(std::cin, input);
    
    // 转换为小写
    std::transform(input.begin(), input.end(), input.begin(), ::tolower);
    
    return input == "y" || input == "yes";
}

// ============================================================================
// 界面显示工具
// ============================================================================

void EmailClient::clearScreen() {
    system(CLEAR_SCREEN);
}

void EmailClient::pause() {
    std::cout << std::endl;
    std::cout << "按 Enter 键继续...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

void EmailClient::printSeparator(char c, int length) {
    std::cout << std::string(length, c) << std::endl;
}

void EmailClient::printHeader(const std::string& title) {
    printSeparator('=', 70);
    std::cout << "  " << title << std::endl;
    printSeparator('=', 70);
    std::cout << std::endl;
}

void EmailClient::printSuccess(const std::string& message) {
    std::cout << "✓ " << message << std::endl;
}

void EmailClient::printError(const std::string& message) {
    std::cout << "✗ " << message << std::endl;
}

void EmailClient::printInfo(const std::string& message) {
    std::cout << "ℹ " << message << std::endl;
}

void EmailClient::printWarning(const std::string& message) {
    std::cout << "⚠ " << message << std::endl;
}

// ============================================================================
// 格式化显示
// ============================================================================

void EmailClient::displayMailSummary(int index, const Protocol::MailInfo& info) {
    std::cout << std::setw(4) << index << " | ";
    std::cout << std::setw(30) << truncateString(info.from, 30) << " | ";
    std::cout << std::setw(40) << truncateString(info.subject, 40) << " | ";
    std::cout << formatFileSize(info.size) << std::endl;
}

void EmailClient::displayMailContent(const Protocol::MailContent& mail) {
    printSeparator('-', 70);
    std::cout << "发件人: " << mail.from << std::endl;
    std::cout << "收件人: " << mail.to << std::endl;
    std::cout << "主  题: " << mail.subject << std::endl;
    std::cout << "日  期: " << mail.date << std::endl;
    printSeparator('-', 70);
    std::cout << std::endl;
    std::cout << mail.body << std::endl;
    std::cout << std::endl;
    printSeparator('-', 70);
}

void EmailClient::displayAccountCard(const AccountConfig& account, bool isDefault, int index) {
    std::cout << "┌─ 账户 #" << index;
    if (isDefault) {
        std::cout << " [默认]";
    }
    std::cout << std::endl;
    
    std::cout << "│ 名称: " << account.name << std::endl;
    std::cout << "│ 邮箱: " << account.email << std::endl;
    std::cout << "│ SMTP: " << account.smtpServer << ":" << account.smtpPort 
              << (account.smtpUseSSL ? " (SSL/TLS)" : "") << std::endl;
    std::cout << "│ POP3: " << account.pop3Server << ":" << account.pop3Port 
              << (account.pop3UseSSL ? " (SSL)" : "") << std::endl;
    std::cout << "└─────────────────────────────────" << std::endl;
}

void EmailClient::displayProgress(int current, int total, const std::string& prefix) {
    int barWidth = 50;
    float progress = static_cast<float>(current) / total;
    int pos = static_cast<int>(barWidth * progress);
    
    std::cout << prefix << " [";
    for (int i = 0; i < barWidth; ++i) {
        if (i < pos) std::cout << "=";
        else if (i == pos) std::cout << ">";
        else std::cout << " ";
    }
    std::cout << "] " << int(progress * 100.0) << "% (" << current << "/" << total << ")\r";
    std::cout.flush();
}

// ============================================================================
// 工具方法
// ============================================================================

bool EmailClient::checkAccountAvailable() {
    if (m_config.getAccountCount() == 0) {
        printError("还没有配置任何账户，请先添加账户");
        return false;
    }
    return true;
}

bool EmailClient::checkCurrentAccountValid() {
    if (!checkAccountAvailable()) {
        pause();
        return false;
    }
    
    if (!m_currentAccount) {
        printError("当前账户无效，请选择一个账户");
        pause();
        return false;
    }
    
    return true;
}

bool EmailClient::validateEmail(const std::string& email) {
    // 简单的邮箱格式验证
    if (email.empty()) {
        return false;
    }
    
    size_t atPos = email.find('@');
    if (atPos == std::string::npos || atPos == 0 || atPos == email.length() - 1) {
        return false;
    }
    
    size_t dotPos = email.find('.', atPos);
    if (dotPos == std::string::npos || dotPos == email.length() - 1) {
        return false;
    }
    
    return true;
}

std::string EmailClient::formatFileSize(long bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unitIndex = 0;
    double size = bytes;
    
    while (size >= 1024 && unitIndex < 3) {
        size /= 1024;
        unitIndex++;
    }
    
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    return oss.str();
}

std::string EmailClient::truncateString(const std::string& str, size_t maxLength) {
    if (str.length() <= maxLength) {
        return str;
    }
    return str.substr(0, maxLength - 3) + "...";
}

std::string EmailClient::centerText(const std::string& text, int width) {
    int padding = (width - text.length()) / 2;
    if (padding < 0) padding = 0;
    return std::string(padding, ' ') + text;
}

