/**
 * @file test_mime.cpp
 * @brief MIME邮件解析器测试程序
 * @author mikey
 * @date 2025-12-08
 * 
 * 测试MIME解析器的各种功能：
 * - 简单文本邮件
 * - RFC 2047 编码的邮件头
 * - multipart/alternative（文本+HTML）
 * - 带附件的邮件
 * - Base64编码内容
 * - Quoted-Printable编码
 */

#include "core/utils/MIMEParser.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

using namespace EmailClient::Core::Utils;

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
void printInfo(const std::string& message, const std::string& value) {
    std::cout << "  " << std::left << std::setw(20) << message << ": " << value << std::endl;
}

/**
 * @brief 打印解析后的邮件信息
 */
void printParsedMail(const ParsedMail& mail) {
    std::cout << "\n解析结果：" << std::endl;
    printSeparator('-', 70);
    
    printInfo("发件人", mail.from);
    printInfo("收件人", mail.to);
    if (!mail.cc.empty()) {
        printInfo("抄送", mail.cc);
    }
    printInfo("主题", mail.subject);
    printInfo("日期", mail.date);
    if (!mail.messageId.empty()) {
        printInfo("消息ID", mail.messageId);
    }
    
    if (!mail.textBody.empty()) {
        std::cout << "\n纯文本正文 (" << mail.textBody.length() << " 字节)：" << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        size_t previewLen = std::min<size_t>(200, mail.textBody.length());
        std::cout << mail.textBody.substr(0, previewLen);
        if (mail.textBody.length() > 200) {
            std::cout << "\n... (省略 " << (mail.textBody.length() - 200) << " 字符)";
        }
        std::cout << std::endl;
        std::cout << "----------------------------------------" << std::endl;
    }
    
    if (!mail.htmlBody.empty()) {
        std::cout << "\nHTML正文 (" << mail.htmlBody.length() << " 字节)：" << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        size_t previewLen = std::min<size_t>(150, mail.htmlBody.length());
        std::cout << mail.htmlBody.substr(0, previewLen);
        if (mail.htmlBody.length() > 150) {
            std::cout << "...";
        }
        std::cout << std::endl;
        std::cout << "----------------------------------------" << std::endl;
    }
    
    if (mail.hasAttachments()) {
        std::cout << "\n附件列表 (" << mail.attachments.size() << " 个)：" << std::endl;
        for (size_t i = 0; i < mail.attachments.size(); ++i) {
            const auto& att = mail.attachments[i];
            std::cout << "  [" << (i + 1) << "] " << att.filename 
                      << " (" << att.content.length() << " 字节, " 
                      << att.contentType << ")" << std::endl;
        }
    }
}

// ============================================================================
// 测试函数
// ============================================================================

/**
 * @brief 测试1：简单文本邮件
 */
void testSimpleText() {
    printTestTitle("测试1：简单文本邮件");
    
    std::string rawMail = 
        "From: alice@example.com\r\n"
        "To: bob@example.com\r\n"
        "Subject: Simple Text Mail\r\n"
        "Date: Mon, 08 Dec 2025 10:00:00 +0800\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "Hello Bob,\r\n"
        "\r\n"
        "This is a simple text email.\r\n"
        "\r\n"
        "Best regards,\r\n"
        "Alice\r\n";
    
    std::cout << "原始邮件大小: " << rawMail.length() << " 字节" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        printParsedMail(mail);
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试2：中文主题邮件（RFC 2047编码）
 */
void testChineseSubject() {
    printTestTitle("测试2：中文主题邮件（RFC 2047编码）");
    
    // Base64编码的中文主题
    std::string rawMail = 
        "From: sender@qq.com\r\n"
        "To: receiver@163.com\r\n"
        "Subject: =?UTF-8?B?5Lit5paH5rWL6K+V6YKu5Lu2?=\r\n"
        "Date: Mon, 08 Dec 2025 11:00:00 +0800\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "这是一封包含中文主题的邮件。\r\n";
    
    std::cout << "测试RFC 2047 Base64编码的主题" << std::endl;
    std::cout << "编码主题: =?UTF-8?B?5Lit5paH5rWL6K+V6YKu5Lu2?=" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        std::cout << "\n解码后的主题: " << mail.subject << std::endl;
        std::cout << "期望显示: 中文测试邮件" << std::endl;
        printInfo("发件人", mail.from);
        printInfo("收件人", mail.to);
        printInfo("正文", mail.textBody.substr(0, 50) + "...");
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试3：multipart/alternative（文本+HTML）
 */
void testMultipartAlternative() {
    printTestTitle("测试3：multipart/alternative（文本+HTML）");
    
    std::string rawMail = 
        "From: newsletter@company.com\r\n"
        "To: subscriber@example.com\r\n"
        "Subject: Newsletter\r\n"
        "Content-Type: multipart/alternative; boundary=\"----=_Part_001\"\r\n"
        "\r\n"
        "------=_Part_001\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "This is the plain text version.\r\n"
        "Visit our website for more information.\r\n"
        "------=_Part_001\r\n"
        "Content-Type: text/html; charset=UTF-8\r\n"
        "\r\n"
        "<html>\r\n"
        "<body>\r\n"
        "<h1>Welcome to our Newsletter!</h1>\r\n"
        "<p>This is the <strong>HTML version</strong>.</p>\r\n"
        "</body>\r\n"
        "</html>\r\n"
        "------=_Part_001--\r\n";
    
    std::cout << "测试包含纯文本和HTML两种格式的邮件" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        printParsedMail(mail);
        
        if (!mail.textBody.empty() && !mail.htmlBody.empty()) {
            printSuccess("成功提取了纯文本和HTML两种格式");
        }
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试4：带附件的邮件
 */
void testWithAttachment() {
    printTestTitle("测试4：带附件的邮件");
    
    std::string rawMail = 
        "From: sender@example.com\r\n"
        "To: receiver@example.com\r\n"
        "Subject: Mail with Attachment\r\n"
        "Content-Type: multipart/mixed; boundary=\"----=_Part_002\"\r\n"
        "\r\n"
        "------=_Part_002\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "Please find the attached document.\r\n"
        "------=_Part_002\r\n"
        "Content-Type: text/plain; name=\"readme.txt\"\r\n"
        "Content-Transfer-Encoding: base64\r\n"
        "Content-Disposition: attachment; filename=\"readme.txt\"\r\n"
        "\r\n"
        "VGhpcyBpcyBhIHRlc3QgZmlsZS4KSXQgY29udGFpbnMgbXVsdGlwbGUgbGluZXMu\r\n"
        "------=_Part_002--\r\n";
    
    std::cout << "测试包含附件的邮件（Base64编码）" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        printParsedMail(mail);
        
        if (mail.hasAttachments()) {
            std::cout << "\n附件详情：" << std::endl;
            for (const auto& att : mail.attachments) {
                std::cout << "  文件名: " << att.filename << std::endl;
                std::cout << "  类型: " << att.contentType << std::endl;
                std::cout << "  编码: " << att.transferEncoding << std::endl;
                std::cout << "  大小: " << att.content.length() << " 字节" << std::endl;
                
                // 解码并显示内容
                std::string decoded = MIMEParser::decodeContent(att.content, att.transferEncoding);
                std::cout << "  内容: " << decoded << std::endl;
            }
        }
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试5：Base64编码内容
 */
void testBase64Content() {
    printTestTitle("测试5：Base64编码的邮件内容");
    
    std::string rawMail = 
        "From: sender@example.com\r\n"
        "To: receiver@example.com\r\n"
        "Subject: Base64 Encoded Content\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "Content-Transfer-Encoding: base64\r\n"
        "\r\n"
        "SGVsbG8gV29ybGQhClRoaXMgaXMgYSB0ZXN0IG1haWwu\r\n";
        // 解码后：Hello World!\nThis is a test mail.
    
    std::cout << "测试Base64编码的邮件正文" << std::endl;
    std::cout << "编码内容: SGVsbG8gV29ybGQhClRoaXMgaXMgYSB0ZXN0IG1haWwu" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        std::cout << "\n解码后的内容:" << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        std::cout << mail.textBody << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        std::cout << "期望显示: Hello World!\\nThis is a test mail." << std::endl;
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试6：Quoted-Printable编码
 */
void testQuotedPrintable() {
    printTestTitle("测试6：Quoted-Printable编码");
    
    std::string rawMail = 
        "From: sender@example.com\r\n"
        "To: receiver@example.com\r\n"
        "Subject: QP Test\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "Content-Transfer-Encoding: quoted-printable\r\n"
        "\r\n"
        "Hello=20World=21\r\n"
        "This=20is=20a=20test.\r\n";
        // 解码后：Hello World!\nThis is a test.
    
    std::cout << "测试Quoted-Printable编码的邮件正文" << std::endl;
    std::cout << "编码内容: Hello=20World=21" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        std::cout << "\n解码后的内容:" << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        std::cout << mail.textBody << std::endl;
        std::cout << "----------------------------------------" << std::endl;
        std::cout << "期望显示: Hello World!\\nThis is a test." << std::endl;
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试7：复杂的multipart邮件
 */
void testComplexMultipart() {
    printTestTitle("测试7：复杂的multipart邮件（文本+HTML+附件）");
    
    std::string rawMail = 
        "From: sender@company.com\r\n"
        "To: receiver@example.com\r\n"
        "Subject: Complete Mail Example\r\n"
        "Content-Type: multipart/mixed; boundary=\"----=_Outer\"\r\n"
        "\r\n"
        "------=_Outer\r\n"
        "Content-Type: multipart/alternative; boundary=\"----=_Inner\"\r\n"
        "\r\n"
        "------=_Inner\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n"
        "\r\n"
        "Plain text version of the email.\r\n"
        "------=_Inner\r\n"
        "Content-Type: text/html; charset=UTF-8\r\n"
        "\r\n"
        "<html><body><p>HTML version of the email.</p></body></html>\r\n"
        "------=_Inner--\r\n"
        "------=_Outer\r\n"
        "Content-Type: application/octet-stream; name=\"data.bin\"\r\n"
        "Content-Transfer-Encoding: base64\r\n"
        "Content-Disposition: attachment; filename=\"data.bin\"\r\n"
        "\r\n"
        "AQIDBA==\r\n"
        "------=_Outer--\r\n";
    
    std::cout << "测试嵌套的multipart结构（alternative内嵌在mixed中）" << std::endl;
    
    MIMEParser parser;
    ParsedMail mail;
    
    if (parser.parse(rawMail, mail)) {
        printSuccess("解析成功");
        printParsedMail(mail);
        
        std::cout << "\n结构分析：" << std::endl;
        std::cout << "  根类型: " << mail.rootPart.contentType << std::endl;
        std::cout << "  子部分数量: " << mail.rootPart.subParts.size() << std::endl;
        
        if (mail.hasAttachments() && !mail.textBody.empty() && !mail.htmlBody.empty()) {
            printSuccess("成功提取了文本、HTML和附件");
        }
    } else {
        printError("解析失败: " + parser.getLastError());
    }
}

/**
 * @brief 测试8：邮件头字段提取
 */
void testHeaderParsing() {
    printTestTitle("测试8：邮件头字段解析");
    
    std::string headerText = 
        "From: sender@example.com\r\n"
        "To: receiver1@example.com, receiver2@example.com\r\n"
        "Cc: cc@example.com\r\n"
        "Subject: Multi-line Subject\r\n"
        " Continuation Line\r\n"
        "Date: Mon, 08 Dec 2025 12:00:00 +0800\r\n"
        "Message-ID: <12345@example.com>\r\n"
        "Content-Type: text/plain; charset=UTF-8\r\n";
    
    std::cout << "测试折叠行和多值头字段" << std::endl;
    
    std::map<std::string, std::string> headers = MIMEParser::parseHeaders(headerText);
    
    std::cout << "\n解析结果：" << std::endl;
    printSeparator('-', 70);
    
    for (const auto& pair : headers) {
        std::cout << "  " << std::left << std::setw(20) << pair.first 
                  << ": " << pair.second << std::endl;
    }
    
    // 验证折叠行是否正确处理
    std::string subject = MIMEParser::getHeader(headers, "Subject");
    if (subject.find("Continuation") != std::string::npos) {
        printSuccess("折叠行处理正确");
    } else {
        printError("折叠行处理失败");
    }
}

/**
 * @brief 测试9：Content-Type解析
 */
void testContentTypeParsing() {
    printTestTitle("测试9：Content-Type解析");
    
    struct TestCase {
        std::string input;
        std::string expectedType;
        std::string description;
    };
    
    TestCase cases[] = {
        {"text/plain; charset=UTF-8", "text/plain", "简单类型"},
        {"multipart/mixed; boundary=\"abc123\"", "multipart/mixed", "带边界参数"},
        {"image/jpeg; name=\"photo.jpg\"", "image/jpeg", "带文件名"},
        {"text/html; charset=UTF-8; format=flowed", "text/html", "多个参数"}
    };
    
    int passed = 0;
    int total = sizeof(cases) / sizeof(cases[0]);
    
    for (const auto& testCase : cases) {
        std::cout << "\n测试: " << testCase.description << std::endl;
        std::cout << "  输入: " << testCase.input << std::endl;
        
        std::string type;
        std::map<std::string, std::string> params;
        MIMEParser::parseContentType(testCase.input, type, params);
        
        std::cout << "  类型: " << type << std::endl;
        std::cout << "  参数: ";
        for (const auto& p : params) {
            std::cout << p.first << "=" << p.second << " ";
        }
        std::cout << std::endl;
        
        if (type == testCase.expectedType) {
            printSuccess("解析正确");
            passed++;
        } else {
            printError("解析失败");
        }
    }
    
    std::cout << "\n总结: " << passed << "/" << total << " 通过" << std::endl;
}

/**
 * @brief 测试10：编码解码
 */
void testEncodingDecoding() {
    printTestTitle("测试10：内容编码解码");
    
    std::cout << "\n测试1: Base64内容解码" << std::endl;
    std::string base64Content = "SGVsbG8gV29ybGQh";  // "Hello World!"
    std::string decoded1 = MIMEParser::decodeBase64(base64Content);
    std::cout << "  输入: " << base64Content << std::endl;
    std::cout << "  输出: " << decoded1 << std::endl;
    std::cout << "  期望: Hello World!" << std::endl;
    if (decoded1 == "Hello World!") {
        printSuccess("Base64解码正确");
    }
    
    std::cout << "\n测试2: Quoted-Printable内容解码" << std::endl;
    std::string qpContent = "Hello=20World=21";  // "Hello World!"
    std::string decoded2 = MIMEParser::decodeQuotedPrintable(qpContent);
    std::cout << "  输入: " << qpContent << std::endl;
    std::cout << "  输出: " << decoded2 << std::endl;
    std::cout << "  期望: Hello World!" << std::endl;
    if (decoded2 == "Hello World!") {
        printSuccess("Quoted-Printable解码正确");
    }
    
    std::cout << "\n测试3: RFC 2047邮件头解码" << std::endl;
    std::string encodedHeader = "=?UTF-8?B?5rWL6K+V?=";  // "测试"
    std::string decoded3 = MIMEParser::decodeHeader(encodedHeader);
    std::cout << "  输入: " << encodedHeader << std::endl;
    std::cout << "  输出: " << decoded3 << std::endl;
    std::cout << "  (应显示中文)" << std::endl;
}

// ============================================================================
// 主函数
// ============================================================================

int main() {
    printTestTitle("MIME邮件解析器测试程序");
    
    std::cout << "\n";
    std::cout << "本测试程序将测试以下功能：" << std::endl;
    std::cout << "  1. 简单文本邮件解析" << std::endl;
    std::cout << "  2. RFC 2047 编码的邮件头" << std::endl;
    std::cout << "  3. multipart/alternative（文本+HTML）" << std::endl;
    std::cout << "  4. 带附件的邮件" << std::endl;
    std::cout << "  5. Base64编码内容" << std::endl;
    std::cout << "  6. Quoted-Printable编码" << std::endl;
    std::cout << "  7. 复杂的multipart结构" << std::endl;
    std::cout << "  8. 邮件头字段解析" << std::endl;
    std::cout << "  9. Content-Type解析" << std::endl;
    std::cout << " 10. 编码解码功能" << std::endl;
    std::cout << "\n";
    
    // 运行所有测试
    testSimpleText();
    testChineseSubject();
    testMultipartAlternative();
    testWithAttachment();
    testBase64Content();
    testQuotedPrintable();
    testComplexMultipart();
    testHeaderParsing();
    testContentTypeParsing();
    testEncodingDecoding();
    
    // 总结
    printTestTitle("测试完成");
    std::cout << "\n";
    printSuccess("MIME解析器功能测试已全部完成！");
    std::cout << "\nMIME解析器已准备就绪，可用于：" << std::endl;
    std::cout << "  - 解析POP3接收的邮件" << std::endl;
    std::cout << "  - 提取邮件正文（文本和HTML）" << std::endl;
    std::cout << "  - 提取和保存附件" << std::endl;
    std::cout << "  - 处理各种邮件编码" << std::endl;
    
    printSeparator('=', 70);
    std::cout << std::endl;
    
    return 0;
}

