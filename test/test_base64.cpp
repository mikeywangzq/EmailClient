/**
 * @file test_base64.cpp
 * @brief Base64编解码功能测试程序
 * @author mikey
 * @date 2025-12-08
 * 
 * 全面测试Base64编解码功能，包括：
 * - 基本编解码
 * - 边界情况
 * - 特殊字符
 * - 二进制数据
 * - 往返测试
 * - 邮件场景
 */

#include "core/utils/Base64.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <string>
#include <cstring>

using namespace EmailClient::Core::Utils;

// ============================================================================
// 工具函数
// ============================================================================

/**
 * @brief 打印分隔线
 */
void printSeparator(char c = '=', int length = 80) {
    for (int i = 0; i < length; ++i) {
        std::cout << c;
    }
    std::cout << std::endl;
}

/**
 * @brief 打印测试标题
 */
void printTestTitle(const std::string& title) {
    std::cout << "\n";
    printSeparator('=', 80);
    std::cout << "  " << title << std::endl;
    printSeparator('=', 80);
}

/**
 * @brief 打印子标题
 */
void printSubtitle(const std::string& subtitle) {
    std::cout << "\n" << subtitle << std::endl;
    printSeparator('-', 80);
}

/**
 * @brief 打印测试结果
 */
void printResult(const std::string& testName, bool passed) {
    std::cout << "[" << (passed ? "✓" : "✗") << "] " << testName;
    if (passed) {
        std::cout << " - 通过" << std::endl;
    } else {
        std::cout << " - 失败" << std::endl;
    }
}

/**
 * @brief 将字节数组转为十六进制字符串
 */
std::string toHex(const unsigned char* data, size_t length, size_t maxDisplay = 32) {
    std::ostringstream oss;
    size_t displayLength = (length > maxDisplay) ? maxDisplay : length;
    
    for (size_t i = 0; i < displayLength; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') 
            << static_cast<int>(data[i]);
        if (i < displayLength - 1) {
            oss << " ";
        }
    }
    
    if (length > maxDisplay) {
        oss << " ... (+" << (length - maxDisplay) << " 字节)";
    }
    
    return oss.str();
}

/**
 * @brief 将向量转为十六进制字符串
 */
std::string toHex(const std::vector<unsigned char>& data, size_t maxDisplay = 32) {
    if (data.empty()) {
        return "(空)";
    }
    return toHex(data.data(), data.size(), maxDisplay);
}

// ============================================================================
// 测试函数
// ============================================================================

/**
 * @brief 基本编解码测试
 */
void testBasic() {
    printTestTitle("测试1: 基本编解码");
    
    struct TestCase {
        std::string input;
        std::string expected;
        std::string description;
    };
    
    // 标准测试用例（来自RFC 4648）
    TestCase cases[] = {
        {"Man", "TWFu", "3字节数据（无填充）"},
        {"Ma", "TWE=", "2字节数据（1个填充符）"},
        {"M", "TQ==", "1字节数据（2个填充符）"},
        {"", "", "空字符串"},
        {"f", "Zg==", "单字符 'f'"},
        {"fo", "Zm8=", "两字符 'fo'"},
        {"foo", "Zm9v", "三字符 'foo'"},
        {"foob", "Zm9vYg==", "四字符 'foob'"},
        {"fooba", "Zm9vYmE=", "五字符 'fooba'"},
        {"foobar", "Zm9vYmFy", "六字符 'foobar'"}
    };
    
    int passed = 0;
    int total = sizeof(cases) / sizeof(cases[0]);
    
    for (const auto& testCase : cases) {
        std::cout << "\n测试: " << testCase.description << std::endl;
        std::cout << "  输入: \"" << testCase.input << "\"" << std::endl;
        
        // 编码测试
        std::string encoded = Base64::encodeString(testCase.input);
        std::cout << "  编码: \"" << encoded << "\"" << std::endl;
        std::cout << "  期望: \"" << testCase.expected << "\"" << std::endl;
        
        bool encodeMatch = (encoded == testCase.expected);
        
        // 解码测试
        std::string decoded = Base64::decodeString(encoded);
        bool decodeMatch = (decoded == testCase.input);
        
        std::cout << "  解码: \"" << decoded << "\"" << std::endl;
        
        // 结果
        bool testPassed = encodeMatch && decodeMatch;
        printResult(testCase.description, testPassed);
        
        if (testPassed) {
            passed++;
        }
    }
    
    std::cout << "\n总结: " << passed << "/" << total << " 通过" << std::endl;
}

/**
 * @brief 特殊字符测试
 */
void testSpecialChars() {
    printTestTitle("测试2: 特殊字符");
    
    struct TestCase {
        std::string input;
        std::string expected;
        std::string description;
    };
    
    TestCase cases[] = {
        {"Hello, World!", "SGVsbG8sIFdvcmxkIQ==", "标点符号"},
        {"ABC123!@#", "QUJDMTIzIUAj", "字母数字和符号"},
        {"\n\r\t", "CQ0J", "控制字符"},
        {"  spaces  ", "ICBzcGFjZXMgIA==", "空格"},
        {"中文测试", "5Lit5paH5rWL6K+V", "UTF-8中文"}
    };
    
    int passed = 0;
    int total = sizeof(cases) / sizeof(cases[0]);
    
    for (const auto& testCase : cases) {
        std::cout << "\n测试: " << testCase.description << std::endl;
        std::cout << "  输入: \"" << testCase.input << "\" (" 
                  << testCase.input.length() << " 字节)" << std::endl;
        
        // 编码
        std::string encoded = Base64::encodeString(testCase.input);
        std::cout << "  编码: \"" << encoded << "\"" << std::endl;
        std::cout << "  期望: \"" << testCase.expected << "\"" << std::endl;
        
        bool encodeMatch = (encoded == testCase.expected);
        
        // 解码
        std::string decoded = Base64::decodeString(encoded);
        bool decodeMatch = (decoded == testCase.input);
        
        // 结果
        bool testPassed = encodeMatch && decodeMatch;
        printResult(testCase.description, testPassed);
        
        if (testPassed) {
            passed++;
        }
    }
    
    std::cout << "\n总结: " << passed << "/" << total << " 通过" << std::endl;
}

/**
 * @brief 二进制数据测试
 */
void testBinary() {
    printTestTitle("测试3: 二进制数据");
    
    std::cout << "\n测试: 包含所有字节值(0x00-0xFF)" << std::endl;
    
    // 创建包含所有字节值的数据
    unsigned char binaryData[256];
    for (int i = 0; i < 256; ++i) {
        binaryData[i] = static_cast<unsigned char>(i);
    }
    
    std::cout << "  原始数据 (前32字节): " << toHex(binaryData, 256, 32) << std::endl;
    
    // 编码
    std::string encoded = Base64::encode(binaryData, 256);
    std::cout << "  编码长度: " << encoded.length() << " 字符" << std::endl;
    std::cout << "  编码结果 (前64字符): " 
              << encoded.substr(0, 64) << "..." << std::endl;
    
    // 解码
    std::vector<unsigned char> decoded = Base64::decode(encoded);
    std::cout << "  解码长度: " << decoded.size() << " 字节" << std::endl;
    std::cout << "  解码数据 (前32字节): " << toHex(decoded, 32) << std::endl;
    
    // 验证
    bool passed = (decoded.size() == 256);
    if (passed) {
        for (int i = 0; i < 256; ++i) {
            if (decoded[i] != binaryData[i]) {
                passed = false;
                std::cout << "  错误: 字节 " << i << " 不匹配" << std::endl;
                break;
            }
        }
    }
    
    printResult("二进制数据往返测试", passed);
}

/**
 * @brief 往返测试（不同长度）
 */
void testRoundTrip() {
    printTestTitle("测试4: 往返测试（编码后解码）");
    
    std::cout << "\n测试: 各种长度的随机数据（1-100字节）" << std::endl;
    
    int passed = 0;
    int total = 100;
    int failCount = 0;
    
    for (int length = 1; length <= 100; ++length) {
        // 生成测试数据
        std::string original;
        for (int i = 0; i < length; ++i) {
            original += static_cast<char>('A' + (i % 26));
        }
        
        // 编码
        std::string encoded = Base64::encodeString(original);
        
        // 解码
        std::string decoded = Base64::decodeString(encoded);
        
        // 验证
        if (decoded == original) {
            passed++;
        } else {
            failCount++;
            if (failCount <= 5) {  // 只显示前5个失败
                std::cout << "  失败: 长度 " << length << std::endl;
            }
        }
    }
    
    std::cout << "\n总结: " << passed << "/" << total << " 通过" << std::endl;
    printResult("往返测试", passed == total);
}

/**
 * @brief 边界和错误情况测试
 */
void testEdgeCases() {
    printTestTitle("测试5: 边界和错误情况");
    
    int passed = 0;
    int total = 0;
    
    // 测试1: 空字符串
    {
        total++;
        std::cout << "\n测试: 空字符串编码" << std::endl;
        std::string encoded = Base64::encodeString("");
        std::string decoded = Base64::decodeString(encoded);
        bool testPassed = (encoded == "" && decoded == "");
        printResult("空字符串", testPassed);
        if (testPassed) passed++;
    }
    
    // 测试2: 只有空白字符的Base64字符串
    {
        total++;
        std::cout << "\n测试: 包含空白字符的Base64字符串" << std::endl;
        std::string base64WithSpaces = "SGVs bG8s\nIFdv\tcmxk IQ==";
        std::string decoded = Base64::decodeString(base64WithSpaces);
        bool testPassed = (decoded == "Hello, World!");
        std::cout << "  输入: \"" << base64WithSpaces << "\"" << std::endl;
        std::cout << "  解码: \"" << decoded << "\"" << std::endl;
        printResult("空白字符处理", testPassed);
        if (testPassed) passed++;
    }
    
    // 测试3: 验证函数
    {
        total++;
        std::cout << "\n测试: Base64格式验证" << std::endl;
        bool valid1 = Base64::isValidBase64("SGVsbG8=");
        bool valid2 = !Base64::isValidBase64("Hello!");
        bool valid3 = !Base64::isValidBase64("SGVs");  // 长度不是4的倍数
        bool testPassed = valid1 && valid2 && valid3;
        std::cout << "  \"SGVsbG8=\": " << (valid1 ? "合法" : "非法") << std::endl;
        std::cout << "  \"Hello!\": " << (valid2 ? "非法（正确）" : "合法（错误）") << std::endl;
        std::cout << "  \"SGVs\": " << (valid3 ? "非法（正确）" : "合法（错误）") << std::endl;
        printResult("格式验证", testPassed);
        if (testPassed) passed++;
    }
    
    // 测试4: 长度计算
    {
        total++;
        std::cout << "\n测试: 长度计算函数" << std::endl;
        bool testPassed = true;
        testPassed &= (Base64::getEncodedLength(3) == 4);
        testPassed &= (Base64::getEncodedLength(6) == 8);
        testPassed &= (Base64::getEncodedLength(5) == 8);
        testPassed &= (Base64::getDecodedLength(4) == 3);
        testPassed &= (Base64::getDecodedLength(8) == 6);
        std::cout << "  getEncodedLength(3) = " << Base64::getEncodedLength(3) 
                  << " (期望: 4)" << std::endl;
        std::cout << "  getEncodedLength(5) = " << Base64::getEncodedLength(5) 
                  << " (期望: 8)" << std::endl;
        std::cout << "  getDecodedLength(4) = " << Base64::getDecodedLength(4) 
                  << " (期望: 3)" << std::endl;
        printResult("长度计算", testPassed);
        if (testPassed) passed++;
    }
    
    std::cout << "\n总结: " << passed << "/" << total << " 通过" << std::endl;
}

/**
 * @brief 邮件场景测试
 */
void testEmailScenario() {
    printTestTitle("测试6: 邮件场景应用");
    
    std::cout << "\n场景1: SMTP AUTH PLAIN认证" << std::endl;
    printSeparator('-', 80);
    
    // SMTP AUTH PLAIN格式: \0username\0password
    std::string username = "test@qq.com";
    std::string password = "pass123";
    
    std::cout << "用户名: " << username << std::endl;
    std::cout << "密码: " << password << std::endl;
    
    // 方式1: 分别编码用户名和密码
    std::string encodedUsername = Base64::encodeString(username);
    std::string encodedPassword = Base64::encodeString(password);
    
    std::cout << "\n编码后的用户名: " << encodedUsername << std::endl;
    std::cout << "编码后的密码: " << encodedPassword << std::endl;
    
    // 方式2: AUTH PLAIN格式（\0username\0password）
    std::string authPlain;
    authPlain += '\0';
    authPlain += username;
    authPlain += '\0';
    authPlain += password;
    
    std::string encodedAuthPlain = Base64::encodeString(authPlain);
    std::cout << "\nAUTH PLAIN编码: " << encodedAuthPlain << std::endl;
    std::cout << "SMTP命令示例: AUTH PLAIN " << encodedAuthPlain << std::endl;
    
    // 验证解码
    std::string decodedAuthPlain = Base64::decodeString(encodedAuthPlain);
    bool authCorrect = (decodedAuthPlain == authPlain);
    printResult("SMTP认证编码", authCorrect);
    
    std::cout << "\n场景2: 邮件附件文件名编码" << std::endl;
    printSeparator('-', 80);
    
    std::string filename = "测试文档.pdf";
    std::string encodedFilename = Base64::encodeString(filename);
    
    std::cout << "原始文件名: " << filename << std::endl;
    std::cout << "编码后: " << encodedFilename << std::endl;
    std::cout << "邮件头格式: =?UTF-8?B?" << encodedFilename << "?=" << std::endl;
    
    std::string decodedFilename = Base64::decodeString(encodedFilename);
    bool filenameCorrect = (decodedFilename == filename);
    printResult("文件名编码", filenameCorrect);
    
    std::cout << "\n场景3: 简单文本附件" << std::endl;
    printSeparator('-', 80);
    
    std::string attachment = "这是一个测试附件的内容。\n包含多行文本。\n";
    std::string encodedAttachment = Base64::encodeString(attachment);
    
    std::cout << "附件内容 (" << attachment.length() << " 字节):" << std::endl;
    std::cout << attachment << std::endl;
    std::cout << "Base64编码后 (" << encodedAttachment.length() << " 字符):" << std::endl;
    std::cout << encodedAttachment << std::endl;
    
    std::string decodedAttachment = Base64::decodeString(encodedAttachment);
    bool attachmentCorrect = (decodedAttachment == attachment);
    printResult("附件编码", attachmentCorrect);
}

/**
 * @brief 性能测试
 */
void testPerformance() {
    printTestTitle("测试7: 性能测试");
    
    std::cout << "\n测试: 大数据编解码" << std::endl;
    
    // 创建1MB的测试数据
    const size_t dataSize = 1024 * 1024;  // 1MB
    std::string largeData;
    largeData.reserve(dataSize);
    
    for (size_t i = 0; i < dataSize; ++i) {
        largeData += static_cast<char>('A' + (i % 26));
    }
    
    std::cout << "  数据大小: " << dataSize << " 字节 (1 MB)" << std::endl;
    
    // 编码
    std::string encoded = Base64::encodeString(largeData);
    std::cout << "  编码后大小: " << encoded.length() << " 字符 (~" 
              << (encoded.length() / 1024) << " KB)" << std::endl;
    
    // 解码
    std::string decoded = Base64::decodeString(encoded);
    std::cout << "  解码后大小: " << decoded.length() << " 字节" << std::endl;
    
    // 验证
    bool passed = (decoded == largeData);
    printResult("大数据往返测试", passed);
    
    if (passed) {
        std::cout << "  编码膨胀率: " << std::fixed << std::setprecision(2) 
                  << (100.0 * encoded.length() / largeData.length()) << "%" << std::endl;
    }
}

// ============================================================================
// 主函数
// ============================================================================

int main() {
    printSeparator('=', 80);
    std::cout << "  Base64 编码解码测试程序" << std::endl;
    printSeparator('=', 80);
    
    try {
        // 运行所有测试
        testBasic();
        testSpecialChars();
        testBinary();
        testRoundTrip();
        testEdgeCases();
        testEmailScenario();
        testPerformance();
        
        // 总结
        printTestTitle("测试完成");
        std::cout << "\n所有测试已完成！" << std::endl;
        std::cout << "\nBase64工具类已准备就绪，可用于邮件客户端开发。" << std::endl;
        printSeparator('=', 80);
        std::cout << std::endl;
        
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "\n发生异常: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "\n发生未知异常" << std::endl;
        return 1;
    }
}

