/**
 * @file test_pop3.cpp
 * @brief POP3客户端功能测试程序
 * @author mikey
 * @date 2025-12-08
 * 
 * ============================================================================
 * POP3测试使用说明（重要！）
 * ============================================================================
 * 
 * 1. 修改下面的配置常量为你的真实邮箱信息
 * 2. 端口选择：
 *    - 995: SSL加密（需要SSL/TLS支持，当前版本暂不支持）
 *    - 110: 明文连接（不安全但可用于测试）
 * 3. 确保邮箱已开启POP3服务：
 *    - QQ邮箱: 设置 -> 账户 -> 开启POP3/SMTP服务
 *    - 163邮箱: 设置 -> POP3/SMTP/IMAP -> 开启POP3服务
 * 4. 必须使用授权码，不是登录密码
 * 5. 测试前确保邮箱中至少有一封邮件
 * 6. 注意：当前版本不支持SSL，请使用110端口
 * 
 * ============================================================================
 */

#include "core/protocol/POP3Client.h"
#include <iostream>
#include <iomanip>
#include <vector>

using namespace EmailClient::Core::Protocol;

// ============================================================================
// 配置常量 - 请修改为你的邮箱信息
// ============================================================================

// POP3服务器配置
const std::string POP3_SERVER = "pop.qq.com";     // POP3服务器地址
const int POP3_PORT = 110;                        // 端口（110=明文，995=SSL）
// 注意：当前版本不支持SSL加密，请使用110端口

// 登录凭据（重要：使用授权码而非登录密码）
const std::string USERNAME = "your_email@qq.com";      // 修改：你的邮箱地址
const std::string PASSWORD = "your_authorization_code"; // 修改：授权码

// ============================================================================
// 辅助函数
// ============================================================================

/**
 * @brief 打印分隔线
 */
void printSeparator(char c = '=', int length = 70) {
    std::cout << "\n";
    for (int i = 0; i < length; ++i) {
        std::cout << c;
    }
    std::cout << std::endl;
}

/**
 * @brief 打印测试标题
 */
void printTestTitle(const std::string& title) {
    printSeparator('=', 70);
    std::cout << "  " << title << std::endl;
    printSeparator('=', 70);
}

/**
 * @brief 打印成功消息
 */
void printSuccess(const std::string& message) {
    std::cout << "✓ " << message << std::endl;
}

/**
 * @brief 打印失败消息
 */
void printError(const std::string& message) {
    std::cout << "✗ " << message << std::endl;
}

/**
 * @brief 打印信息消息
 */
void printInfo(const std::string& message) {
    std::cout << "  " << message << std::endl;
}

/**
 * @brief 打印邮件信息
 */
void printMailInfo(const MailInfo& info) {
    std::cout << "  #" << std::left << std::setw(5) << info.id 
              << "  大小: " << std::setw(10) << info.size << " 字节" << std::endl;
}

/**
 * @brief 打印邮件内容
 */
void printMailContent(const MailContent& mail) {
    std::cout << "\n";
    printSeparator('-', 70);
    std::cout << "邮件编号: #" << mail.id << std::endl;
    std::cout << "发件人:   " << mail.from << std::endl;
    std::cout << "收件人:   " << mail.to << std::endl;
    std::cout << "主题:     " << mail.subject << std::endl;
    std::cout << "日期:     " << mail.date << std::endl;
    printSeparator('-', 70);
    
    std::cout << "\n正文预览（前300字符）:" << std::endl;
    std::cout << "----------------------------------------" << std::endl;
    
    size_t previewLength = std::min<size_t>(300, mail.content.length());
    std::string preview = mail.content.substr(0, previewLength);
    std::cout << preview;
    
    if (mail.content.length() > 300) {
        std::cout << "\n... (省略 " << (mail.content.length() - 300) << " 字符)";
    }
    
    std::cout << "\n----------------------------------------" << std::endl;
    std::cout << "原始邮件大小: " << mail.rawContent.length() << " 字节" << std::endl;
}

/**
 * @brief 检查配置是否已修改
 */
bool checkConfiguration() {
    if (USERNAME == "your_email@qq.com" || 
        PASSWORD == "your_authorization_code") {
        
        printTestTitle("配置检查失败");
        std::cerr << "错误：请先修改测试程序中的配置信息！\n" << std::endl;
        std::cerr << "需要修改的配置：" << std::endl;
        std::cerr << "  1. USERNAME - 你的邮箱地址" << std::endl;
        std::cerr << "  2. PASSWORD - 邮箱授权码（不是登录密码）" << std::endl;
        std::cerr << "\n请参考文件开头的使用说明。\n" << std::endl;
        return false;
    }
    return true;
}

// ============================================================================
// 测试函数
// ============================================================================

/**
 * @brief 测试1：连接POP3服务器
 */
bool testConnection() {
    printTestTitle("测试1：连接POP3服务器");
    
    printInfo("服务器: " + POP3_SERVER);
    printInfo("端口: " + std::to_string(POP3_PORT));
    std::cout << std::endl;
    
    POP3Client pop3;
    
    std::cout << "正在连接..." << std::endl;
    if (pop3.connect(POP3_SERVER, POP3_PORT)) {
        printSuccess("连接成功");
        printSuccess("收到服务器欢迎消息");
        pop3.disconnect();
        return true;
    } else {
        printError("连接失败");
        printError("错误信息: " + pop3.getLastError());
        if (POP3_PORT == 995) {
            printInfo("提示：端口995需要SSL支持，当前版本暂不支持");
            printInfo("      请尝试使用110端口（明文连接）");
        }
        return false;
    }
}

/**
 * @brief 测试2：POP3认证
 */
bool testAuthentication() {
    printTestTitle("测试2：POP3身份认证");
    
    printInfo("用户名: " + USERNAME);
    printInfo("使用USER + PASS认证方式");
    std::cout << std::endl;
    
    POP3Client pop3;
    
    // 连接
    std::cout << "步骤1：连接服务器..." << std::endl;
    if (!pop3.connect(POP3_SERVER, POP3_PORT)) {
        printError("连接失败: " + pop3.getLastError());
        return false;
    }
    printSuccess("连接成功");
    
    // 认证
    std::cout << "\n步骤2：进行身份认证..." << std::endl;
    if (pop3.login(USERNAME, PASSWORD)) {
        printSuccess("认证成功");
        printInfo("用户名和密码验证通过");
        pop3.disconnect();
        return true;
    } else {
        printError("认证失败");
        printError("错误信息: " + pop3.getLastError());
        printInfo("提示：请检查授权码是否正确（不是登录密码）");
        pop3.disconnect();
        return false;
    }
}

/**
 * @brief 测试3：获取邮件统计
 */
bool testMailCount() {
    printTestTitle("测试3：获取邮件统计信息");
    
    POP3Client pop3;
    
    // 连接和认证
    if (!pop3.connect(POP3_SERVER, POP3_PORT)) {
        printError("连接失败: " + pop3.getLastError());
        return false;
    }
    
    if (!pop3.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
    
    // 获取邮件统计
    std::cout << "正在获取邮件统计..." << std::endl;
    int count;
    size_t totalSize;
    
    if (pop3.getMailCount(count, totalSize)) {
        printSuccess("邮件统计成功");
        std::cout << "\n";
        printInfo("邮件数量: " + std::to_string(count) + " 封");
        printInfo("总大小:   " + std::to_string(totalSize) + " 字节 (" + 
                  std::to_string(totalSize / 1024) + " KB)");
        pop3.disconnect();
        return true;
    } else {
        printError("获取失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
}

/**
 * @brief 测试4：列出所有邮件
 */
bool testListMails() {
    printTestTitle("测试4：列出所有邮件");
    
    POP3Client pop3;
    
    // 连接和认证
    if (!pop3.connect(POP3_SERVER, POP3_PORT)) {
        printError("连接失败: " + pop3.getLastError());
        return false;
    }
    
    if (!pop3.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
    
    // 列出邮件
    std::cout << "正在获取邮件列表..." << std::endl;
    std::vector<MailInfo> mailList;
    
    if (pop3.listMails(mailList)) {
        printSuccess("获取邮件列表成功");
        std::cout << "\n共有 " << mailList.size() << " 封邮件：" << std::endl;
        std::cout << std::endl;
        
        if (!mailList.empty()) {
            std::cout << "  " << std::left << std::setw(8) << "编号" 
                      << std::setw(20) << "大小(字节)" << std::endl;
            printSeparator('-', 70);
            
            // 显示前10封邮件
            size_t displayCount = std::min<size_t>(10, mailList.size());
            for (size_t i = 0; i < displayCount; ++i) {
                printMailInfo(mailList[i]);
            }
            
            if (mailList.size() > 10) {
                printInfo("... (省略 " + std::to_string(mailList.size() - 10) + " 封邮件)");
            }
        } else {
            printInfo("邮箱中没有邮件");
        }
        
        pop3.disconnect();
        return true;
    } else {
        printError("获取失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
}

/**
 * @brief 测试5：获取邮件内容
 */
bool testRetrieveMail() {
    printTestTitle("测试5：获取邮件内容");
    
    printInfo("获取第一封邮件的完整内容");
    std::cout << std::endl;
    
    POP3Client pop3;
    
    // 连接和认证
    if (!pop3.connect(POP3_SERVER, POP3_PORT)) {
        printError("连接失败: " + pop3.getLastError());
        return false;
    }
    
    if (!pop3.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
    
    // 获取邮件
    std::cout << "正在下载邮件..." << std::endl;
    MailContent mail;
    
    if (pop3.retrieveMail(1, mail)) {
        printSuccess("邮件获取成功");
        printMailContent(mail);
        pop3.disconnect();
        return true;
    } else {
        printError("获取失败: " + pop3.getLastError());
        printInfo("提示：请确保邮箱中至少有一封邮件");
        pop3.disconnect();
        return false;
    }
}

/**
 * @brief 测试6：获取邮件头预览
 */
bool testMailTop() {
    printTestTitle("测试6：获取邮件头预览");
    
    printInfo("获取第一封邮件的头部和前5行正文");
    std::cout << std::endl;
    
    POP3Client pop3;
    
    // 连接和认证
    if (!pop3.connect(POP3_SERVER, POP3_PORT)) {
        printError("连接失败: " + pop3.getLastError());
        return false;
    }
    
    if (!pop3.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + pop3.getLastError());
        pop3.disconnect();
        return false;
    }
    
    // 获取邮件头
    std::cout << "正在获取邮件头..." << std::endl;
    std::string header;
    
    if (pop3.retrieveMailTop(1, 5, header)) {
        printSuccess("邮件头获取成功");
        std::cout << "\n" << std::string(70, '-') << std::endl;
        std::cout << "邮件头（前5行正文）:" << std::endl;
        std::cout << std::string(70, '-') << std::endl;
        std::cout << header << std::endl;
        std::cout << std::string(70, '-') << std::endl;
        pop3.disconnect();
        return true;
    } else {
        printError("获取失败: " + pop3.getLastError());
        printInfo("提示：某些POP3服务器可能不支持TOP命令");
        pop3.disconnect();
        return false;
    }
}

/**
 * @brief 测试7：删除邮件（可选，需谨慎）
 */
void testDeleteMail() {
    printTestTitle("测试7：删除邮件测试（已禁用）");
    
    printInfo("注意：此测试会标记删除邮件，请谨慎使用");
    printInfo("当前已禁用，如需测试请取消注释相关代码");
    std::cout << std::endl;
    
    /*
    // 取消注释以启用删除测试
    POP3Client pop3;
    
    if (!pop3.connect(POP3_SERVER, POP3_PORT) || 
        !pop3.login(USERNAME, PASSWORD)) {
        printError("连接或认证失败");
        return;
    }
    
    // 标记删除第一封邮件
    std::cout << "标记删除邮件#1..." << std::endl;
    if (pop3.deleteMail(1)) {
        printSuccess("邮件已标记为删除");
        printInfo("注意：QUIT命令执行后才会真正删除");
        
        // 取消删除
        std::cout << "\n取消删除标记..." << std::endl;
        if (pop3.resetDelete()) {
            printSuccess("删除标记已取消");
        }
    } else {
        printError("删除失败: " + pop3.getLastError());
    }
    
    pop3.disconnect();
    */
}

// ============================================================================
// 主函数
// ============================================================================

int main() {
    printTestTitle("POP3客户端测试程序");
    
    std::cout << "\n";
    std::cout << "本测试程序将测试以下功能：" << std::endl;
    std::cout << "  1. POP3服务器连接" << std::endl;
    std::cout << "  2. 身份认证（USER + PASS）" << std::endl;
    std::cout << "  3. 获取邮件统计（STAT）" << std::endl;
    std::cout << "  4. 列出所有邮件（LIST）" << std::endl;
    std::cout << "  5. 获取邮件内容（RETR）" << std::endl;
    std::cout << "  6. 获取邮件头预览（TOP）" << std::endl;
    std::cout << "  7. 删除邮件测试（已禁用）" << std::endl;
    std::cout << "\n";
    std::cout << "注意事项：" << std::endl;
    std::cout << "  - 请确保已修改配置信息" << std::endl;
    std::cout << "  - 密码使用授权码，不是登录密码" << std::endl;
    std::cout << "  - 当前版本不支持SSL，请使用110端口" << std::endl;
    std::cout << "  - 确保邮箱中至少有一封邮件" << std::endl;
    std::cout << "\n";
    
    // 检查配置
    if (!checkConfiguration()) {
        return 1;
    }
    
    std::cout << "按回车键开始测试...";
    std::cin.get();
    
    // 运行测试
    int passedTests = 0;
    int totalTests = 6;
    
    if (testConnection()) passedTests++;
    if (testAuthentication()) passedTests++;
    if (testMailCount()) passedTests++;
    if (testListMails()) passedTests++;
    if (testRetrieveMail()) passedTests++;
    if (testMailTop()) passedTests++;
    testDeleteMail();  // 可选测试，不计入通过率
    
    // 总结
    printTestTitle("测试总结");
    std::cout << "\n";
    std::cout << "测试结果: " << passedTests << "/" << totalTests << " 通过" << std::endl;
    
    if (passedTests == totalTests) {
        printSuccess("所有测试通过！POP3客户端工作正常。");
    } else if (passedTests > 0) {
        printInfo("部分测试通过，请检查失败的测试项。");
    } else {
        printError("所有测试失败，请检查配置和网络连接。");
    }
    
    std::cout << "\n";
    printSeparator('=', 70);
    
    return (passedTests == totalTests) ? 0 : 1;
}

