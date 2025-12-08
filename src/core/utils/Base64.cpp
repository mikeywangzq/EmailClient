/**
 * @file Base64.cpp
 * @brief Base64编解码工具类实现
 * @author mikey
 * @date 2025-12-08
 */

#include "Base64.h"
#include <iostream>

namespace EmailClient {
namespace Core {
namespace Utils {

// ============================================================================
// 静态常量定义
// ============================================================================

/**
 * Base64编码字符表
 * 索引 0-63 对应的字符：
 * A-Z (0-25), a-z (26-51), 0-9 (52-61), + (62), / (63)
 */
const char Base64::BASE64_CHARS[] = 
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// ============================================================================
// 公共接口实现
// ============================================================================

std::string Base64::encode(const unsigned char* data, size_t length) {
    // 输入验证
    if (data == nullptr || length == 0) {
        return "";
    }
    
    // 预分配结果字符串空间，提高性能
    // 编码后长度 = ((原长度 + 2) / 3) * 4
    size_t encodedLength = getEncodedLength(length);
    std::string result;
    result.reserve(encodedLength);
    
    size_t i = 0;
    
    // ========================================================================
    // 步骤1: 处理主体部分（每3个字节编码为4个Base64字符）
    // ========================================================================
    while (i + 2 < length) {
        // 将3个字节（24位）组合成一个整数
        // 字节1: data[i]   - 高8位
        // 字节2: data[i+1] - 中8位
        // 字节3: data[i+2] - 低8位
        uint32_t triple = (static_cast<uint32_t>(data[i]) << 16) |
                         (static_cast<uint32_t>(data[i + 1]) << 8) |
                         static_cast<uint32_t>(data[i + 2]);
        
        // 将24位分成4组，每组6位
        // 第1组: 位23-18 (高6位)
        result += BASE64_CHARS[(triple >> 18) & 0x3F];
        // 第2组: 位17-12
        result += BASE64_CHARS[(triple >> 12) & 0x3F];
        // 第3组: 位11-6
        result += BASE64_CHARS[(triple >> 6) & 0x3F];
        // 第4组: 位5-0 (低6位)
        result += BASE64_CHARS[triple & 0x3F];
        
        i += 3;
    }
    
    // ========================================================================
    // 步骤2: 处理尾部（剩余1或2个字节）
    // ========================================================================
    size_t remaining = length - i;
    
    if (remaining == 1) {
        // 剩余1个字节（8位）
        // 需要编码2个Base64字符，添加2个填充符'='
        uint32_t single = static_cast<uint32_t>(data[i]) << 16;
        
        // 第1个字符: 位23-18 (原字节的高6位)
        result += BASE64_CHARS[(single >> 18) & 0x3F];
        // 第2个字符: 位17-12 (原字节的低2位 + 4个0)
        result += BASE64_CHARS[(single >> 12) & 0x3F];
        // 添加2个填充符
        result += PADDING_CHAR;
        result += PADDING_CHAR;
    }
    else if (remaining == 2) {
        // 剩余2个字节（16位）
        // 需要编码3个Base64字符，添加1个填充符'='
        uint32_t pair = (static_cast<uint32_t>(data[i]) << 16) |
                       (static_cast<uint32_t>(data[i + 1]) << 8);
        
        // 第1个字符: 位23-18 (第1字节的高6位)
        result += BASE64_CHARS[(pair >> 18) & 0x3F];
        // 第2个字符: 位17-12 (第1字节的低2位 + 第2字节的高4位)
        result += BASE64_CHARS[(pair >> 12) & 0x3F];
        // 第3个字符: 位11-6 (第2字节的低4位 + 2个0)
        result += BASE64_CHARS[(pair >> 6) & 0x3F];
        // 添加1个填充符
        result += PADDING_CHAR;
    }
    
    return result;
}

std::string Base64::encodeString(const std::string& str) {
    // 将std::string转换为unsigned char*进行编码
    return encode(reinterpret_cast<const unsigned char*>(str.c_str()), 
                  str.length());
}

std::vector<unsigned char> Base64::decode(const std::string& base64Str) {
    // 输入验证
    if (base64Str.empty()) {
        return std::vector<unsigned char>();
    }
    
    // ========================================================================
    // 步骤1: 创建反向查找表（字符到索引的映射）
    // ========================================================================
    // 初始化为-1表示非法字符
    static const int DECODE_TABLE[256] = {
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 0-15
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 16-31
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63,  // 32-47 ('+' = 62, '/' = 63)
        52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1,  // 48-63 ('0'-'9' = 52-61)
        -1,  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14,  // 64-79 ('A'-'O' = 0-14)
        15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1,  // 80-95 ('P'-'Z' = 15-25)
        -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40,  // 96-111 ('a'-'o' = 26-40)
        41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1,  // 112-127 ('p'-'z' = 41-51)
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 128-143
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 144-159
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 160-175
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 176-191
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 192-207
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 208-223
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,  // 224-239
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1   // 240-255
    };
    
    // ========================================================================
    // 步骤2: 过滤空白字符，只保留有效的Base64字符
    // ========================================================================
    std::string filtered;
    filtered.reserve(base64Str.length());
    
    for (char c : base64Str) {
        if (!isWhitespace(static_cast<unsigned char>(c))) {
            filtered += c;
        }
    }
    
    // 检查长度是否为4的倍数
    if (filtered.length() % 4 != 0) {
        std::cerr << "[Base64] 错误: Base64字符串长度必须是4的倍数" << std::endl;
        return std::vector<unsigned char>();
    }
    
    // ========================================================================
    // 步骤3: 计算填充符数量和实际数据长度
    // ========================================================================
    size_t paddingCount = 0;
    if (filtered.length() >= 1 && filtered[filtered.length() - 1] == PADDING_CHAR) {
        paddingCount++;
    }
    if (filtered.length() >= 2 && filtered[filtered.length() - 2] == PADDING_CHAR) {
        paddingCount++;
    }
    
    // 预分配结果向量空间
    size_t decodedLength = getDecodedLength(filtered.length()) - paddingCount;
    std::vector<unsigned char> result;
    result.reserve(decodedLength);
    
    // ========================================================================
    // 步骤4: 解码主体部分（每4个Base64字符解码为3个字节）
    // ========================================================================
    size_t i = 0;
    while (i < filtered.length()) {
        // 读取4个Base64字符
        unsigned char c1 = filtered[i];
        unsigned char c2 = (i + 1 < filtered.length()) ? filtered[i + 1] : PADDING_CHAR;
        unsigned char c3 = (i + 2 < filtered.length()) ? filtered[i + 2] : PADDING_CHAR;
        unsigned char c4 = (i + 3 < filtered.length()) ? filtered[i + 3] : PADDING_CHAR;
        
        // 获取对应的索引值（0-63）
        int v1 = DECODE_TABLE[c1];
        int v2 = DECODE_TABLE[c2];
        int v3 = (c3 != PADDING_CHAR) ? DECODE_TABLE[c3] : 0;
        int v4 = (c4 != PADDING_CHAR) ? DECODE_TABLE[c4] : 0;
        
        // 验证字符合法性
        if (v1 == -1 || v2 == -1 || 
            (c3 != PADDING_CHAR && v3 == -1) || 
            (c4 != PADDING_CHAR && v4 == -1)) {
            std::cerr << "[Base64] 错误: 包含非法Base64字符" << std::endl;
            return std::vector<unsigned char>();
        }
        
        // 将4个6位值（24位）组合成整数
        // v1: 位23-18
        // v2: 位17-12
        // v3: 位11-6
        // v4: 位5-0
        uint32_t triple = (static_cast<uint32_t>(v1) << 18) |
                         (static_cast<uint32_t>(v2) << 12) |
                         (static_cast<uint32_t>(v3) << 6) |
                         static_cast<uint32_t>(v4);
        
        // 提取3个字节
        // 第1个字节: 位23-16
        result.push_back(static_cast<unsigned char>((triple >> 16) & 0xFF));
        
        // 如果不是填充符，继续提取
        if (c3 != PADDING_CHAR) {
            // 第2个字节: 位15-8
            result.push_back(static_cast<unsigned char>((triple >> 8) & 0xFF));
        }
        
        if (c4 != PADDING_CHAR) {
            // 第3个字节: 位7-0
            result.push_back(static_cast<unsigned char>(triple & 0xFF));
        }
        
        i += 4;
    }
    
    return result;
}

std::string Base64::decodeString(const std::string& base64Str) {
    // 解码为字节向量
    std::vector<unsigned char> decoded = decode(base64Str);
    
    // 转换为std::string
    if (decoded.empty()) {
        return "";
    }
    
    return std::string(decoded.begin(), decoded.end());
}

bool Base64::isValidBase64(const std::string& str) {
    if (str.empty()) {
        return true;
    }
    
    // 过滤空白字符
    std::string filtered;
    for (char c : str) {
        if (!isWhitespace(static_cast<unsigned char>(c))) {
            filtered += c;
        }
    }
    
    // 检查长度是否为4的倍数
    if (filtered.length() % 4 != 0) {
        return false;
    }
    
    // 检查每个字符是否合法
    for (size_t i = 0; i < filtered.length(); ++i) {
        unsigned char c = filtered[i];
        
        // 最后两个字符可以是填充符
        if (c == PADDING_CHAR) {
            if (i < filtered.length() - 2) {
                return false; // 填充符只能出现在最后
            }
            continue;
        }
        
        // 检查是否为Base64字符
        if (!isBase64Char(c)) {
            return false;
        }
    }
    
    return true;
}

size_t Base64::getEncodedLength(size_t dataLength) {
    // 编码后长度 = ((原长度 + 2) / 3) * 4
    return ((dataLength + 2) / 3) * 4;
}

size_t Base64::getDecodedLength(size_t base64Length) {
    // 解码后最大长度 = (Base64长度 / 4) * 3
    // 实际长度可能因填充符而减少1或2字节
    return (base64Length / 4) * 3;
}

// ============================================================================
// 私有辅助方法实现
// ============================================================================

bool Base64::isBase64Char(unsigned char c) {
    // 检查是否为A-Z, a-z, 0-9, +, /
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           (c == '+') ||
           (c == '/');
}

int Base64::getBase64Value(unsigned char c) {
    // A-Z: 0-25
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    // a-z: 26-51
    if (c >= 'a' && c <= 'z') {
        return c - 'a' + 26;
    }
    // 0-9: 52-61
    if (c >= '0' && c <= '9') {
        return c - '0' + 52;
    }
    // +: 62
    if (c == '+') {
        return 62;
    }
    // /: 63
    if (c == '/') {
        return 63;
    }
    
    // 非法字符
    return -1;
}

bool Base64::isWhitespace(unsigned char c) {
    // 空格、换行(\n)、回车(\r)、制表符(\t)
    return (c == ' ') || (c == '\n') || (c == '\r') || (c == '\t');
}

} // namespace Utils
} // namespace Core
} // namespace EmailClient

