/**
 * @file Base64.h
 * @brief Base64编解码工具类
 * @author mikey
 * @date 2025-12-08
 * 
 * Base64是一种基于64个可打印字符来表示二进制数据的编码方法。
 * 主要用于在邮件系统中编码用户名、密码、附件等数据。
 * 
 * 编码原理：
 * - 将3个8位字节(24位)分成4组，每组6位
 * - 每组6位用一个Base64字符表示
 * - 不足3字节时用'='填充
 * 
 * 标准字符集：
 * - A-Z (索引 0-25)
 * - a-z (索引 26-51)
 * - 0-9 (索引 52-61)
 * - +   (索引 62)
 * - /   (索引 63)
 * - =   (填充符)
 */

#ifndef BASE64_H
#define BASE64_H

#include <string>
#include <vector>
#include <cstdint>

namespace EmailClient {
namespace Core {
namespace Utils {

/**
 * @class Base64
 * @brief Base64编解码静态工具类
 * 
 * 提供Base64编码和解码功能，所有方法均为静态方法。
 * 符合RFC 4648标准。
 * 
 * 使用示例：
 * @code
 * // 示例1: 编码字符串
 * std::string text = "Hello, World!";
 * std::string encoded = Base64::encodeString(text);
 * std::cout << "编码结果: " << encoded << std::endl;
 * // 输出: SGVsbG8sIFdvcmxkIQ==
 * 
 * // 示例2: 解码字符串
 * std::string decoded = Base64::decodeString(encoded);
 * std::cout << "解码结果: " << decoded << std::endl;
 * // 输出: Hello, World!
 * 
 * // 示例3: 编码二进制数据
 * unsigned char data[] = {0x48, 0x65, 0x6C, 0x6C, 0x6F};
 * std::string encoded2 = Base64::encode(data, sizeof(data));
 * 
 * // 示例4: 解码到二进制数据
 * std::vector<unsigned char> decoded2 = Base64::decode(encoded2);
 * 
 * // 示例5: SMTP认证编码
 * std::string username = "user@example.com";
 * std::string password = "password123";
 * std::string authString = "\0" + username + "\0" + password;
 * std::string authEncoded = Base64::encodeString(authString);
 * @endcode
 */
class Base64 {
public:
    /**
     * @brief 编码二进制数据为Base64字符串
     * 
     * 将任意二进制数据编码为Base64格式的字符串。
     * 
     * @param data 要编码的数据指针
     * @param length 数据长度（字节数）
     * @return std::string Base64编码后的字符串
     * 
     * @note 如果data为nullptr或length为0，返回空字符串
     * @note 编码结果长度约为原数据的4/3倍
     * 
     * @par 编码示例：
     * @code
     * unsigned char data[] = {0x4D, 0x61, 0x6E}; // "Man"
     * std::string result = Base64::encode(data, 3);
     * // 结果: "TWFu"
     * @endcode
     */
    static std::string encode(const unsigned char* data, size_t length);
    
    /**
     * @brief 编码std::string为Base64字符串
     * 
     * 便捷方法，直接编码std::string类型的数据。
     * 
     * @param str 要编码的字符串
     * @return std::string Base64编码后的字符串
     * 
     * @note 会将字符串的所有字节（包括\0）进行编码
     * 
     * @par 使用示例：
     * @code
     * std::string text = "Hello";
     * std::string encoded = Base64::encodeString(text);
     * // 结果: "SGVsbG8="
     * @endcode
     */
    static std::string encodeString(const std::string& str);
    
    /**
     * @brief 解码Base64字符串为二进制数据
     * 
     * 将Base64编码的字符串解码为原始二进制数据。
     * 
     * @param base64Str Base64编码的字符串
     * @return std::vector<unsigned char> 解码后的二进制数据
     * 
     * @note 解码时会自动跳过空白字符（空格、换行、制表符）
     * @note 如果输入包含非法字符，返回空向量
     * @note 如果输入长度不是4的倍数（去除填充后），返回空向量
     * 
     * @par 解码示例：
     * @code
     * std::string base64 = "TWFu";
     * std::vector<unsigned char> data = Base64::decode(base64);
     * // 结果: {0x4D, 0x61, 0x6E} 即 "Man"
     * @endcode
     */
    static std::vector<unsigned char> decode(const std::string& base64Str);
    
    /**
     * @brief 解码Base64字符串为std::string
     * 
     * 便捷方法，直接将Base64字符串解码为std::string。
     * 
     * @param base64Str Base64编码的字符串
     * @return std::string 解码后的字符串
     * 
     * @note 如果解码失败，返回空字符串
     * @note 适用于编码的是文本数据的情况
     * 
     * @par 使用示例：
     * @code
     * std::string base64 = "SGVsbG8=";
     * std::string text = Base64::decodeString(base64);
     * // 结果: "Hello"
     * @endcode
     */
    static std::string decodeString(const std::string& base64Str);
    
    /**
     * @brief 验证字符串是否为合法的Base64格式
     * 
     * 检查字符串是否只包含Base64字符集和空白字符。
     * 
     * @param str 要验证的字符串
     * @return true 字符串是合法的Base64格式
     * @return false 字符串包含非法字符
     * 
     * @note 允许包含空白字符（空格、换行、制表符）
     * @note 允许包含填充符'='
     * 
     * @par 使用示例：
     * @code
     * bool valid1 = Base64::isValidBase64("SGVsbG8=");  // true
     * bool valid2 = Base64::isValidBase64("Hello!");     // false
     * @endcode
     */
    static bool isValidBase64(const std::string& str);
    
    /**
     * @brief 计算Base64编码后的长度
     * 
     * 根据原始数据长度计算编码后的字符串长度。
     * 
     * @param dataLength 原始数据长度（字节）
     * @return size_t 编码后的字符串长度（包括填充符）
     * 
     * @note 编码长度 = ((dataLength + 2) / 3) * 4
     * 
     * @par 计算示例：
     * @code
     * size_t len1 = Base64::getEncodedLength(3);  // 4
     * size_t len2 = Base64::getEncodedLength(5);  // 8
     * size_t len3 = Base64::getEncodedLength(6);  // 8
     * @endcode
     */
    static size_t getEncodedLength(size_t dataLength);
    
    /**
     * @brief 计算Base64解码后的最大长度
     * 
     * 根据Base64字符串长度计算解码后的最大数据长度。
     * 
     * @param base64Length Base64字符串长度
     * @return size_t 解码后的最大数据长度（字节）
     * 
     * @note 实际长度可能因填充符而略小
     * @note 解码长度 = (base64Length / 4) * 3
     * 
     * @par 计算示例：
     * @code
     * size_t maxLen1 = Base64::getDecodedLength(4);  // 3
     * size_t maxLen2 = Base64::getDecodedLength(8);  // 6
     * @endcode
     */
    static size_t getDecodedLength(size_t base64Length);

private:
    /**
     * @brief 禁止实例化（工具类）
     */
    Base64() = delete;
    Base64(const Base64&) = delete;
    Base64& operator=(const Base64&) = delete;
    
    /**
     * @brief Base64编码字符表
     * 
     * 索引0-63对应的Base64字符：
     * ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/
     */
    static const char BASE64_CHARS[];
    
    /**
     * @brief 填充字符
     */
    static const char PADDING_CHAR = '=';
    
    /**
     * @brief 检查字符是否为Base64字符
     * 
     * @param c 要检查的字符
     * @return true 是Base64字符（A-Z, a-z, 0-9, +, /）
     * @return false 不是Base64字符
     */
    static bool isBase64Char(unsigned char c);
    
    /**
     * @brief 获取Base64字符对应的数值（0-63）
     * 
     * @param c Base64字符
     * @return int 对应的数值（0-63），如果是非法字符返回-1
     */
    static int getBase64Value(unsigned char c);
    
    /**
     * @brief 检查字符是否为空白字符
     * 
     * @param c 要检查的字符
     * @return true 是空白字符（空格、换行、回车、制表符）
     * @return false 不是空白字符
     */
    static bool isWhitespace(unsigned char c);
};

} // namespace Utils
} // namespace Core
} // namespace EmailClient

#endif // BASE64_H

