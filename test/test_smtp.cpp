/**
 * @file test_smtp.cpp
 * @brief SMTP客户端功能测试程序
 * @author mikey
 * @date 2025-12-08
 * 
 * ============================================================================
 * 使用说明（重要！）
 * ============================================================================
 * 
 * 1. 修改下面的配置常量为你的真实邮箱信息
 * 2. 密码必须使用授权码，不是登录密码！
 * 3. 获取授权码的方法：
 *    - QQ邮箱: 设置 -> 账户 -> 开启SMTP服务 -> 获取授权码
 *    - 163邮箱: 设置 -> POP3/SMTP/IMAP -> 开启SMTP服务 -> 获取授权码
 *    - Gmail: 设置 -> 安全性 -> 两步验证 -> 应用专用密码
 * 4. 确保网络连接正常
 * 5. 首次测试建议发送给自己的邮箱
 * 
 * ============================================================================
 * 配置区域（请修改为你的信息）
 * ============================================================================
 */

#include "core/protocol/SMTPClient.h"
#include <iostream>
#include <string>

using namespace EmailClient::Core::Protocol;

// ============================================================================
// 配置常量 - 请修改为你的邮箱信息
// ============================================================================

// SMTP服务器配置
const std::string SMTP_SERVER = "smtp.qq.com";  // QQ邮箱服务器
// const std::string SMTP_SERVER = "smtp.163.com";  // 163邮箱服务器（可选）
const int SMTP_PORT = 587;  // 587（STARTTLS）或465（直接SSL）或25（明文）

// 登录凭据（重要：使用授权码而非登录密码）
const std::string USERNAME = "592159453@qq.com";      // 你的邮箱地址
const std::string PASSWORD = "ntxyfcdgokxybbed";      // 授权码

// 发件人和收件人
const std::string FROM_EMAIL = "592159453@qq.com";    // 发件人（通常与USERNAME相同）
const std::string TO_EMAIL = "592159453@qq.com";      // 收件人邮箱（先发给自己测试）

// 测试用的额外邮箱（用于多收件人测试）
const std::string CC_EMAIL = "592159453@qq.com";      // 可选：抄送邮箱
const std::string TO_EMAIL_2 = "592159453@qq.com";    // 可选：第二个收件人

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
 * @brief 检查配置是否已修改
 */
bool checkConfiguration() {
    if (USERNAME == "your_email@qq.com" || 
        PASSWORD == "your_authorization_code" ||
        TO_EMAIL == "receiver@example.com") {
        
        printTestTitle("配置检查失败");
        std::cerr << "错误：请先修改测试程序中的配置信息！\n" << std::endl;
        std::cerr << "需要修改的配置：" << std::endl;
        std::cerr << "  1. USERNAME - 你的邮箱地址" << std::endl;
        std::cerr << "  2. PASSWORD - 邮箱授权码（不是登录密码）" << std::endl;
        std::cerr << "  3. FROM_EMAIL - 发件人邮箱" << std::endl;
        std::cerr << "  4. TO_EMAIL - 收件人邮箱" << std::endl;
        std::cerr << "\n请参考文件开头的使用说明。\n" << std::endl;
        return false;
    }
    return true;
}

// ============================================================================
// 测试函数
// ============================================================================

/**
 * @brief 测试1：连接SMTP服务器
 */
bool testConnection() {
    printTestTitle("测试1：连接SMTP服务器");
    
    printInfo("服务器: " + SMTP_SERVER);
    printInfo("端口: " + std::to_string(SMTP_PORT));
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    std::cout << "正在连接..." << std::endl;
    if (smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printSuccess("连接成功");
        printSuccess("收到服务器欢迎消息");
        smtp.disconnect();
        return true;
    } else {
        printError("连接失败");
        printError("错误信息: " + smtp.getLastError());
        return false;
    }
}

/**
 * @brief 测试2：SMTP认证
 */
bool testAuthentication() {
    printTestTitle("测试2：SMTP身份认证");
    
    printInfo("用户名: " + USERNAME);
    printInfo("使用AUTH LOGIN认证方式");
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    // 连接
    std::cout << "步骤1：连接服务器..." << std::endl;
    if (!smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printError("连接失败: " + smtp.getLastError());
        return false;
    }
    printSuccess("连接成功");
    
    // 认证
    std::cout << "\n步骤2：进行身份认证..." << std::endl;
    if (smtp.login(USERNAME, PASSWORD)) {
        printSuccess("认证成功");
        printInfo("用户名和密码验证通过");
        smtp.disconnect();
        return true;
    } else {
        printError("认证失败");
        printError("错误信息: " + smtp.getLastError());
        printInfo("提示：请检查授权码是否正确（不是登录密码）");
        smtp.disconnect();
        return false;
    }
}

/**
 * @brief 测试3：发送简单文本邮件
 */
bool testSendSimpleMail() {
    printTestTitle("测试3：发送简单文本邮件");
    
    printInfo("发件人: " + FROM_EMAIL);
    printInfo("收件人: " + TO_EMAIL);
    printInfo("主题: C++ SMTP客户端测试");
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    // 步骤1: 连接
    std::cout << "步骤1：连接服务器..." << std::endl;
    if (!smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printError("连接失败: " + smtp.getLastError());
        return false;
    }
    printSuccess("连接成功");
    
    // 步骤2: 认证
    std::cout << "\n步骤2：身份认证..." << std::endl;
    if (!smtp.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
    printSuccess("认证成功");
    
    // 步骤3: 设置邮件信息
    std::cout << "\n步骤3：设置邮件信息..." << std::endl;
    smtp.setFrom(FROM_EMAIL);
    smtp.addRecipient(TO_EMAIL);
    smtp.setSubject("C++ SMTP客户端测试");
    smtp.setContent(
        "这是一封来自C++ SMTP客户端的测试邮件。\n\n"
        "测试功能：\n"
        "- Socket连接\n"
        "- SMTP协议实现\n"
        "- Base64认证\n"
        "- 邮件发送\n\n"
        "如果您收到此邮件，说明测试成功！\n\n"
        "发送时间: 2025-12-08\n"
        "祝好！"
    );
    printSuccess("邮件信息设置完成");
    
    // 步骤4: 发送邮件
    std::cout << "\n步骤4：发送邮件..." << std::endl;
    if (smtp.sendMail()) {
        printSuccess("邮件发送成功！");
        printInfo("请检查收件箱（可能在垃圾邮件中）");
        smtp.disconnect();
        return true;
    } else {
        printError("邮件发送失败");
        printError("错误信息: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
}

/**
 * @brief 测试4：发送多收件人邮件
 */
bool testSendMultipleRecipients() {
    printTestTitle("测试4：发送多收件人邮件");
    
    printInfo("发件人: " + FROM_EMAIL);
    printInfo("收件人1: " + TO_EMAIL);
    printInfo("收件人2: " + TO_EMAIL_2);
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    // 连接和认证
    if (!smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printError("连接失败: " + smtp.getLastError());
        return false;
    }
    
    if (!smtp.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
    
    // 设置邮件（多个收件人）
    smtp.setFrom(FROM_EMAIL);
    smtp.addRecipient(TO_EMAIL);
    smtp.addRecipient(TO_EMAIL_2);  // 添加第二个收件人
    smtp.setSubject("多收件人测试邮件");
    smtp.setContent(
        "这是一封发送给多个收件人的测试邮件。\n\n"
        "所有收件人都能看到彼此的邮箱地址。\n\n"
        "祝好！"
    );
    
    // 发送
    std::cout << "正在发送给多个收件人..." << std::endl;
    if (smtp.sendMail()) {
        printSuccess("多收件人邮件发送成功！");
        smtp.disconnect();
        return true;
    } else {
        printError("发送失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
}

/**
 * @brief 测试5：发送带抄送的邮件
 */
bool testSendWithCc() {
    printTestTitle("测试5：发送带抄送的邮件");
    
    printInfo("发件人: " + FROM_EMAIL);
    printInfo("收件人: " + TO_EMAIL);
    printInfo("抄送: " + CC_EMAIL);
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    // 连接和认证
    if (!smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printError("连接失败: " + smtp.getLastError());
        return false;
    }
    
    if (!smtp.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
    
    // 设置邮件（包含抄送）
    smtp.setFrom(FROM_EMAIL);
    smtp.addRecipient(TO_EMAIL);
    smtp.addCc(CC_EMAIL);  // 添加抄送
    smtp.setSubject("抄送测试邮件");
    smtp.setContent(
        "这是一封包含抄送的测试邮件。\n\n"
        "抄送收件人可以看到这封邮件，\n"
        "所有人都能看到抄送列表。\n\n"
        "祝好！"
    );
    
    // 发送
    std::cout << "正在发送带抄送的邮件..." << std::endl;
    if (smtp.sendMail()) {
        printSuccess("抄送邮件发送成功！");
        smtp.disconnect();
        return true;
    } else {
        printError("发送失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
}

/**
 * @brief 测试6：发送中文邮件
 */
bool testSendChineseMail() {
    printTestTitle("测试6：发送中文邮件");
    
    printInfo("测试UTF-8编码的中文邮件");
    std::cout << std::endl;
    
    SMTPClient smtp;
    
    // 连接和认证
    if (!smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        printError("连接失败: " + smtp.getLastError());
        return false;
    }
    
    if (!smtp.login(USERNAME, PASSWORD)) {
        printError("认证失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
    
    // 设置中文邮件
    smtp.setFrom(FROM_EMAIL);
    smtp.addRecipient(TO_EMAIL);
    smtp.setSubject("中文测试邮件 - UTF-8编码");
    smtp.setContent(
        "您好！\n\n"
        "这是一封测试中文编码的邮件。\n\n"
        "测试内容：\n"
        "1. 中文主题\n"
        "2. 中文正文\n"
        "3. UTF-8编码\n\n"
        "如果您能正常阅读此邮件，说明中文编码正常。\n\n"
        "祝好！\n"
        "发件人：C++ SMTP客户端"
    );
    
    // 发送
    std::cout << "正在发送中文邮件..." << std::endl;
    if (smtp.sendMail()) {
        printSuccess("中文邮件发送成功！");
        smtp.disconnect();
        return true;
    } else {
        printError("发送失败: " + smtp.getLastError());
        smtp.disconnect();
        return false;
    }
}

/**
 * @brief 测试7：错误处理
 */
void testErrorHandling() {
    printTestTitle("测试7：错误处理");
    
    SMTPClient smtp;
    
    // 测试1: 未连接就发送邮件
    std::cout << "测试1：未连接状态下发送邮件" << std::endl;
    smtp.setFrom(FROM_EMAIL);
    smtp.addRecipient(TO_EMAIL);
    smtp.setSubject("Test");
    smtp.setContent("Test");
    
    if (!smtp.sendMail()) {
        printSuccess("正确捕获错误: " + smtp.getLastError());
    } else {
        printError("未能捕获错误");
    }
    
    // 测试2: 连接到无效服务器
    std::cout << "\n测试2：连接到无效服务器" << std::endl;
    if (!smtp.connect("invalid.smtp.server.xyz", 587)) {
        printSuccess("正确捕获错误: " + smtp.getLastError());
    } else {
        printError("未能捕获错误");
        smtp.disconnect();
    }
    
    // 测试3: 使用错误的密码
    std::cout << "\n测试3：使用错误的密码认证" << std::endl;
    if (smtp.connect(SMTP_SERVER, SMTP_PORT)) {
        if (!smtp.login(USERNAME, "wrong_password")) {
            printSuccess("正确捕获认证错误: " + smtp.getLastError());
        } else {
            printError("未能捕获认证错误");
        }
        smtp.disconnect();
    }
}

// ============================================================================
// 主函数
// ============================================================================

int main() {
    printTestTitle("SMTP客户端测试程序");
    
    std::cout << "\n";
    std::cout << "本测试程序将测试以下功能：" << std::endl;
    std::cout << "  1. SMTP服务器连接" << std::endl;
    std::cout << "  2. 身份认证（AUTH LOGIN）" << std::endl;
    std::cout << "  3. 发送简单邮件" << std::endl;
    std::cout << "  4. 发送多收件人邮件" << std::endl;
    std::cout << "  5. 发送带抄送的邮件" << std::endl;
    std::cout << "  6. 发送中文邮件" << std::endl;
    std::cout << "  7. 错误处理" << std::endl;
    std::cout << "\n";
    std::cout << "注意：" << std::endl;
    std::cout << "  - 请确保已修改配置信息" << std::endl;
    std::cout << "  - 密码使用授权码，不是登录密码" << std::endl;
    std::cout << "  - 测试将实际发送邮件" << std::endl;
    std::cout << "\n";
    
    // 检查配置
    if (!checkConfiguration()) {
        return 1;
    }
    
    std::cout << "按回车键开始测试...";
    std::cin.get();
    
    // 运行测试
    int passedTests = 0;
    int totalTests = 7;
    
    if (testConnection()) passedTests++;
    if (testAuthentication()) passedTests++;
    if (testSendSimpleMail()) passedTests++;
    if (testSendMultipleRecipients()) passedTests++;
    if (testSendWithCc()) passedTests++;
    if (testSendChineseMail()) passedTests++;
    testErrorHandling();  // 错误处理测试不计入通过率
    
    // 总结
    printTestTitle("测试总结");
    std::cout << "\n";
    std::cout << "测试结果: " << passedTests << "/" << totalTests << " 通过" << std::endl;
    
    if (passedTests == totalTests) {
        printSuccess("所有测试通过！SMTP客户端工作正常。");
    } else {
        printError("部分测试失败，请检查错误信息。");
    }
    
    std::cout << "\n";
    printSeparator('=', 70);
    
    return (passedTests == totalTests) ? 0 : 1;
}

