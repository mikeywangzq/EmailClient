/**
 * @file MIMEParser.cpp
 * @brief MIME邮件解析器实现
 * @author mikey
 * @date 2025-12-08
 */

#include "MIMEParser.h"
#include "Base64.h"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>

namespace EmailClient {
namespace Core {
namespace Utils {

// ============================================================================
// 构造函数和析构函数
// ============================================================================

MIMEParser::MIMEParser()
    : m_lastError("")
{
    std::cout << "[MIMEParser] MIME解析器已创建" << std::endl;
}

MIMEParser::~MIMEParser() {
    std::cout << "[MIMEParser] MIME解析器已销毁" << std::endl;
}

// ============================================================================
// 主要解析方法
// ============================================================================

bool MIMEParser::parse(const std::string& rawMail, ParsedMail& result) {
    std::cout << "[MIMEParser] 开始解析邮件 (" << rawMail.length() << " 字节)" << std::endl;
    
    // 保存原始内容
    result.rawContent = rawMail;
    
    // 步骤1: 分离邮件头和邮件正文
    std::string headerText, bodyText;
    if (!splitHeaderAndBody(rawMail, headerText, bodyText)) {
        setLastError("无法分离邮件头和正文");
        std::cerr << "[MIMEParser] " << m_lastError << std::endl;
        return false;
    }
    
    std::cout << "[MIMEParser] 邮件头大小: " << headerText.length() << " 字节" << std::endl;
    std::cout << "[MIMEParser] 邮件正文大小: " << bodyText.length() << " 字节" << std::endl;
    
    // 步骤2: 解析邮件头
    result.headers = parseHeaders(headerText);
    std::cout << "[MIMEParser] 解析到 " << result.headers.size() << " 个邮件头字段" << std::endl;
    
    // 步骤3: 提取关键头字段并解码
    result.from = decodeHeader(getHeader(result.headers, "From"));
    result.to = decodeHeader(getHeader(result.headers, "To"));
    result.cc = decodeHeader(getHeader(result.headers, "Cc"));
    result.subject = decodeHeader(getHeader(result.headers, "Subject"));
    result.date = getHeader(result.headers, "Date");
    result.messageId = getHeader(result.headers, "Message-ID");
    result.replyTo = decodeHeader(getHeader(result.headers, "Reply-To"));
    
    std::cout << "[MIMEParser] 发件人: " << result.from << std::endl;
    std::cout << "[MIMEParser] 收件人: " << result.to << std::endl;
    std::cout << "[MIMEParser] 主题: " << result.subject << std::endl;
    
    // 步骤4: 获取Content-Type
    std::string contentType = getHeader(result.headers, "Content-Type");
    
    // 步骤5: 初始化根MIME部分
    result.rootPart.content = bodyText;
    
    if (!contentType.empty()) {
        // 解析Content-Type
        std::string type;
        std::map<std::string, std::string> params;
        parseContentType(contentType, type, params);
        
        result.rootPart.contentType = type;
        result.rootPart.charset = params["charset"];
        result.rootPart.boundary = params["boundary"];
        
        std::cout << "[MIMEParser] Content-Type: " << type << std::endl;
        if (!result.rootPart.charset.empty()) {
            std::cout << "[MIMEParser] Charset: " << result.rootPart.charset << std::endl;
        }
        if (!result.rootPart.boundary.empty()) {
            std::cout << "[MIMEParser] Boundary: " << result.rootPart.boundary << std::endl;
        }
        
        // 获取Content-Transfer-Encoding
        result.rootPart.transferEncoding = getHeader(result.headers, "Content-Transfer-Encoding");
        if (!result.rootPart.transferEncoding.empty()) {
            std::cout << "[MIMEParser] Transfer-Encoding: " << result.rootPart.transferEncoding << std::endl;
        }
        
        // 解析MIME结构
        if (result.rootPart.isMultipart() && !result.rootPart.boundary.empty()) {
            // 处理multipart类型
            if (!parseMultipart(bodyText, result.rootPart.boundary, result.rootPart)) {
                setLastError("Multipart解析失败");
                std::cerr << "[MIMEParser] " << m_lastError << std::endl;
                return false;
            }
        } else {
            // 单个MIME部分
            if (!parseMIMEPart(bodyText, result.rootPart)) {
                setLastError("MIME部分解析失败");
                std::cerr << "[MIMEParser] " << m_lastError << std::endl;
                // 不算致命错误，继续处理
            }
        }
    } else {
        // 简单邮件（没有Content-Type头）
        std::cout << "[MIMEParser] 简单邮件格式（无MIME）" << std::endl;
        result.rootPart.contentType = "text/plain";
        result.rootPart.charset = "UTF-8";
        result.textBody = bodyText;
    }
    
    // 步骤6: 提取文本正文
    extractTextBodies(result.rootPart, result);
    
    // 步骤7: 提取附件
    extractAttachments(result.rootPart, result.attachments);
    
    std::cout << "[MIMEParser] 解析完成" << std::endl;
    std::cout << "[MIMEParser]   纯文本正文: " << result.textBody.length() << " 字节" << std::endl;
    std::cout << "[MIMEParser]   HTML正文: " << result.htmlBody.length() << " 字节" << std::endl;
    std::cout << "[MIMEParser]   附件数量: " << result.attachments.size() << std::endl;
    
    return true;
}

// ============================================================================
// 邮件头解析
// ============================================================================

std::map<std::string, std::string> MIMEParser::parseHeaders(const std::string& headerText) {
    std::map<std::string, std::string> headers;
    
    std::istringstream iss(headerText);
    std::string line;
    std::string currentHeader;
    std::string currentValue;
    
    while (std::getline(iss, line)) {
        // 移除行尾的\r
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        
        // 检查是否是折行（以空格或Tab开始）
        if (!line.empty() && (line[0] == ' ' || line[0] == '\t')) {
            // 这是上一个头字段的继续行
            if (!currentHeader.empty()) {
                currentValue += " ";
                // 移除前导空白
                size_t start = 0;
                while (start < line.length() && std::isspace(line[start])) {
                    start++;
                }
                currentValue += line.substr(start);
            }
        } else {
            // 保存上一个头字段
            if (!currentHeader.empty()) {
                headers[currentHeader] = currentValue;
            }
            
            // 解析新的头字段
            size_t colonPos = line.find(':');
            if (colonPos != std::string::npos) {
                currentHeader = line.substr(0, colonPos);
                // 去除头字段名的空白
                currentHeader = MIMEParser().trimString(currentHeader);
                
                // 提取值（跳过冒号后的空格）
                currentValue = "";
                if (colonPos + 1 < line.length()) {
                    currentValue = line.substr(colonPos + 1);
                    // 去除前导空白
                    size_t start = 0;
                    while (start < currentValue.length() && std::isspace(currentValue[start])) {
                        start++;
                    }
                    if (start < currentValue.length()) {
                        currentValue = currentValue.substr(start);
                    } else {
                        currentValue = "";
                    }
                }
            }
        }
    }
    
    // 保存最后一个头字段
    if (!currentHeader.empty()) {
        headers[currentHeader] = currentValue;
    }
    
    return headers;
}

std::string MIMEParser::getHeader(const std::map<std::string, std::string>& headers,
                                  const std::string& name) {
    // 直接查找（精确匹配）
    auto it = headers.find(name);
    if (it != headers.end()) {
        return it->second;
    }
    
    // 不区分大小写查找
    std::string lowerName = MIMEParser().toLowerCase(name);
    for (const auto& pair : headers) {
        if (MIMEParser().toLowerCase(pair.first) == lowerName) {
            return pair.second;
        }
    }
    
    return "";
}

// ============================================================================
// RFC 2047 邮件头编码解码
// ============================================================================

std::string MIMEParser::decodeHeader(const std::string& encoded) {
    // 处理RFC 2047编码的邮件头
    // 格式：=?charset?encoding?encoded-text?=
    
    if (encoded.find("=?") == std::string::npos) {
        return encoded;  // 不是编码的，直接返回
    }
    
    std::string result = encoded;
    size_t pos = 0;
    
    // 查找并处理所有编码块
    while ((pos = result.find("=?", pos)) != std::string::npos) {
        // 查找编码块结尾
        size_t endPos = result.find("?=", pos + 2);
        if (endPos == std::string::npos) {
            break;  // 没有找到结束标记
        }
        
        // 提取完整的编码块
        std::string encodedBlock = result.substr(pos, endPos - pos + 2);
        
        // 解析编码块：=?charset?encoding?text?=
        size_t q1 = encodedBlock.find('?', 2);
        size_t q2 = encodedBlock.find('?', q1 + 1);
        size_t q3 = encodedBlock.find("?=", q2 + 1);
        
        if (q1 != std::string::npos && q2 != std::string::npos && q3 != std::string::npos) {
            std::string charset = encodedBlock.substr(2, q1 - 2);
            std::string encoding = encodedBlock.substr(q1 + 1, q2 - q1 - 1);
            std::string encodedText = encodedBlock.substr(q2 + 1, q3 - q2 - 1);
            
            std::string decoded;
            
            // 根据编码方式解码
            if (encoding == "B" || encoding == "b") {
                // Base64编码
                decoded = Base64::decodeString(encodedText);
            } else if (encoding == "Q" || encoding == "q") {
                // Quoted-Printable编码
                decoded = decodeQuotedPrintableHeader(encodedText);
            } else {
                // 未知编码，保持原样
                decoded = encodedText;
            }
            
            // 替换编码块为解码后的文本
            result.replace(pos, endPos - pos + 2, decoded);
            pos += decoded.length();
        } else {
            // 格式不正确，跳过
            pos = endPos + 2;
        }
    }
    
    return result;
}

std::string MIMEParser::decodeBase64Header(const std::string& encoded) {
    return Base64::decodeString(encoded);
}

std::string MIMEParser::decodeQuotedPrintableHeader(const std::string& encoded) {
    std::string result = encoded;
    
    // 替换下划线为空格（RFC 2047特殊规则）
    std::replace(result.begin(), result.end(), '_', ' ');
    
    // 解码=XX形式的字符
    size_t pos = 0;
    while ((pos = result.find('=', pos)) != std::string::npos) {
        if (pos + 2 < result.length()) {
            std::string hexStr = result.substr(pos + 1, 2);
            try {
                int value = std::stoi(hexStr, nullptr, 16);
                result.replace(pos, 3, 1, static_cast<char>(value));
            } catch (...) {
                pos++;
            }
        } else {
            break;
        }
    }
    
    return result;
}

// ============================================================================
// Content-Type 解析
// ============================================================================

void MIMEParser::parseContentType(const std::string& contentType,
                                  std::string& type,
                                  std::map<std::string, std::string>& params) {
    params.clear();
    
    if (contentType.empty()) {
        type = "text/plain";
        return;
    }
    
    // 分割主类型和参数
    size_t semicolonPos = contentType.find(';');
    
    if (semicolonPos != std::string::npos) {
        // 提取主类型
        type = MIMEParser().trimString(contentType.substr(0, semicolonPos));
        
        // 解析参数
        std::string paramsStr = contentType.substr(semicolonPos + 1);
        std::istringstream iss(paramsStr);
        std::string param;
        
        // 分割参数（注意：参数值可能包含引号）
        while (std::getline(iss, param, ';')) {
            size_t eqPos = param.find('=');
            if (eqPos != std::string::npos) {
                std::string name = MIMEParser().trimString(param.substr(0, eqPos));
                std::string value = MIMEParser().trimString(param.substr(eqPos + 1));
                
                // 移除引号
                if (value.length() >= 2 && value.front() == '"' && value.back() == '"') {
                    value = value.substr(1, value.length() - 2);
                }
                
                params[name] = value;
            }
        }
    } else {
        // 只有主类型，没有参数
        type = MIMEParser().trimString(contentType);
    }
    
    // 转换为小写以便比较
    std::transform(type.begin(), type.end(), type.begin(), ::tolower);
}

// ============================================================================
// 辅助方法
// ============================================================================

bool MIMEParser::splitHeaderAndBody(const std::string& content,
                                    std::string& header,
                                    std::string& body) const {
    // 查找连续的两个换行符（\r\n\r\n 或 \n\n）
    size_t pos = content.find("\r\n\r\n");
    
    if (pos != std::string::npos) {
        header = content.substr(0, pos);
        body = content.substr(pos + 4);  // 跳过\r\n\r\n
        return true;
    }
    
    // 尝试查找\n\n
    pos = content.find("\n\n");
    if (pos != std::string::npos) {
        header = content.substr(0, pos);
        body = content.substr(pos + 2);  // 跳过\n\n
        return true;
    }
    
    // 没有找到分隔符，整个内容作为头部
    header = content;
    body = "";
    return false;
}

std::string MIMEParser::trimString(const std::string& str) const {
    if (str.empty()) {
        return str;
    }
    
    size_t start = 0;
    size_t end = str.length() - 1;
    
    // 去除前导空白
    while (start < str.length() && std::isspace(static_cast<unsigned char>(str[start]))) {
        start++;
    }
    
    // 去除尾随空白
    while (end > start && std::isspace(static_cast<unsigned char>(str[end]))) {
        end--;
    }
    
    if (start > end) {
        return "";
    }
    
    return str.substr(start, end - start + 1);
}

std::string MIMEParser::toLowerCase(const std::string& str) const {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), 
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

// ============================================================================
// MIME部分解析
// ============================================================================

bool MIMEParser::parseMIMEPart(const std::string& content, MIMEPart& part) {
    std::cout << "[MIMEParser] 解析MIME部分 (" << content.length() << " 字节)" << std::endl;
    
    // 分离头部和正文
    std::string header, body;
    if (splitHeaderAndBody(content, header, body)) {
        // 解析头部
        part.headers = parseHeaders(header);
        part.content = body;
    } else {
        // 没有头部，整个内容作为正文
        part.content = content;
    }
    
    // 提取Content-Type信息
    std::string contentType = getHeader(part.headers, "Content-Type");
    if (!contentType.empty()) {
        std::string type;
        std::map<std::string, std::string> params;
        parseContentType(contentType, type, params);
        
        part.contentType = type;
        part.charset = params["charset"];
        part.boundary = params["boundary"];
        if (params.find("name") != params.end()) {
            part.filename = params["name"];
        }
    }
    
    // 提取Content-Transfer-Encoding
    part.transferEncoding = getHeader(part.headers, "Content-Transfer-Encoding");
    if (part.transferEncoding.empty()) {
        part.transferEncoding = "7bit";  // 默认值
    }
    
    // 提取Content-Disposition
    part.contentDisposition = getHeader(part.headers, "Content-Disposition");
    if (!part.contentDisposition.empty()) {
        // 尝试从Content-Disposition中提取文件名
        std::string filename = extractFilename(part.contentDisposition);
        if (!filename.empty()) {
            part.filename = filename;
        }
    }
    
    // 如果是multipart，解析子部分
    if (part.isMultipart() && !part.boundary.empty()) {
        return parseMultipart(part.content, part.boundary, part);
    }
    
    return true;
}

bool MIMEParser::parseMultipart(const std::string& content, 
                                const std::string& boundary,
                                MIMEPart& part) {
    std::cout << "[MIMEParser] 解析Multipart，boundary: " << boundary << std::endl;
    
    // 分割multipart内容
    std::vector<std::string> parts = splitMultipart(content, boundary);
    
    std::cout << "[MIMEParser] 找到 " << parts.size() << " 个子部分" << std::endl;
    
    // 解析每个子部分
    for (size_t i = 0; i < parts.size(); ++i) {
        if (parts[i].empty()) {
            continue;
        }
        
        MIMEPart subPart;
        if (parseMIMEPart(parts[i], subPart)) {
            part.subParts.push_back(subPart);
        }
    }
    
    return true;
}

std::vector<std::string> MIMEParser::splitMultipart(const std::string& content,
                                                     const std::string& boundary) const {
    std::vector<std::string> parts;
    
    // 构造完整的边界标记
    std::string startBoundary = "--" + boundary;
    std::string endBoundary = "--" + boundary + "--";
    
    size_t pos = 0;
    size_t boundaryLen = startBoundary.length();
    
    // 查找第一个边界
    pos = content.find(startBoundary, pos);
    if (pos == std::string::npos) {
        return parts;  // 没有找到边界
    }
    
    // 跳过第一个边界后的换行
    pos += boundaryLen;
    if (pos < content.length() && content[pos] == '\r') pos++;
    if (pos < content.length() && content[pos] == '\n') pos++;
    
    while (pos < content.length()) {
        // 查找下一个边界
        size_t nextBoundary = content.find(startBoundary, pos);
        
        if (nextBoundary == std::string::npos) {
            break;  // 没有更多边界
        }
        
        // 提取这个部分的内容
        // 需要去除边界前的\r\n
        size_t endPos = nextBoundary;
        if (endPos >= 2 && content[endPos - 2] == '\r' && content[endPos - 1] == '\n') {
            endPos -= 2;
        } else if (endPos >= 1 && content[endPos - 1] == '\n') {
            endPos -= 1;
        }
        
        if (endPos > pos) {
            parts.push_back(content.substr(pos, endPos - pos));
        }
        
        // 检查是否是结束边界
        if (content.compare(nextBoundary, endBoundary.length(), endBoundary) == 0) {
            break;  // 到达结束边界
        }
        
        // 移动到下一个部分
        pos = nextBoundary + boundaryLen;
        if (pos < content.length() && content[pos] == '\r') pos++;
        if (pos < content.length() && content[pos] == '\n') pos++;
    }
    
    return parts;
}

// ============================================================================
// 内容解码
// ============================================================================

std::string MIMEParser::decodeContent(const std::string& content,
                                      const std::string& encoding) {
    std::string lowerEncoding = MIMEParser().toLowerCase(encoding);
    
    if (lowerEncoding == "base64") {
        return decodeBase64(content);
    } else if (lowerEncoding == "quoted-printable") {
        return decodeQuotedPrintable(content);
    } else {
        // 7bit, 8bit, binary 或未知编码，直接返回
        return content;
    }
}

std::string MIMEParser::decodeBase64(const std::string& content) {
    // 清理Base64字符串（移除空白和换行）
    std::string cleaned = MIMEParser().cleanBase64String(content);
    
    // 使用Base64工具解码
    std::vector<unsigned char> decoded = Base64::decode(cleaned);
    
    return std::string(decoded.begin(), decoded.end());
}

std::string MIMEParser::decodeQuotedPrintable(const std::string& content) {
    std::string result;
    
    for (size_t i = 0; i < content.length(); ++i) {
        if (content[i] == '=') {
            if (i + 2 < content.length()) {
                // 检查是否是软换行（=后面跟\r\n或\n）
                if (content[i + 1] == '\r' && i + 2 < content.length() && content[i + 2] == '\n') {
                    // 软换行，跳过
                    i += 2;
                    continue;
                } else if (content[i + 1] == '\n') {
                    // 软换行，跳过
                    i += 1;
                    continue;
                }
                
                // 解码=XX格式
                std::string hex = content.substr(i + 1, 2);
                try {
                    int value = std::stoi(hex, nullptr, 16);
                    result += static_cast<char>(value);
                    i += 2;
                } catch (...) {
                    // 解析失败，保留原样
                    result += content[i];
                }
            } else {
                result += content[i];
            }
        } else {
            result += content[i];
        }
    }
    
    return result;
}

std::string MIMEParser::cleanBase64String(const std::string& base64Str) const {
    std::string result;
    
    for (char c : base64Str) {
        // 只保留Base64有效字符
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '+' || c == '/' || c == '=') {
            result += c;
        }
    }
    
    return result;
}

// ============================================================================
// 内容提取
// ============================================================================

void MIMEParser::extractTextBodies(const MIMEPart& part, ParsedMail& result) {
    // 如果是multipart，递归处理子部分
    if (part.isMultipart()) {
        for (const auto& subPart : part.subParts) {
            extractTextBodies(subPart, result);
        }
        return;
    }
    
    // 如果是附件，跳过
    if (part.isAttachment()) {
        return;
    }
    
    // 解码内容
    std::string decodedContent = decodeContent(part.content, part.transferEncoding);
    
    // 根据类型提取
    if (part.isText() && result.textBody.empty()) {
        result.textBody = decodedContent;
    } else if (part.isHTML() && result.htmlBody.empty()) {
        result.htmlBody = decodedContent;
    }
}

bool MIMEParser::extractAttachments(const MIMEPart& part, 
                                   std::vector<MIMEPart>& attachments) {
    // 如果是multipart，递归处理子部分
    if (part.isMultipart()) {
        for (const auto& subPart : part.subParts) {
            extractAttachments(subPart, attachments);
        }
        return true;
    }
    
    // 如果是附件，添加到列表
    if (part.isAttachment()) {
        attachments.push_back(part);
        return true;
    }
    
    return false;
}

bool MIMEParser::saveAttachment(const MIMEPart& attachment, 
                               const std::string& outputDir) {
    if (attachment.filename.empty()) {
        setLastError("附件没有文件名");
        return false;
    }
    
    // 构造输出文件路径
    std::string filepath = outputDir;
    if (!filepath.empty() && filepath.back() != '/' && filepath.back() != '\\') {
        filepath += "/";
    }
    filepath += attachment.filename;
    
    // 解码附件内容
    std::string decodedContent = decodeContent(attachment.content, 
                                               attachment.transferEncoding);
    
    // 写入文件
    std::ofstream outFile(filepath, std::ios::binary);
    if (!outFile.is_open()) {
        setLastError("无法创建文件: " + filepath);
        return false;
    }
    
    outFile.write(decodedContent.c_str(), decodedContent.length());
    outFile.close();
    
    std::cout << "[MIMEParser] 附件已保存: " << filepath 
              << " (" << decodedContent.length() << " 字节)" << std::endl;
    
    return true;
}

std::string MIMEParser::extractFilename(const std::string& disposition) const {
    // Content-Disposition: attachment; filename="document.pdf"
    // Content-Disposition: inline; filename*=UTF-8''%E6%96%87%E6%A1%A3.pdf
    
    size_t pos = disposition.find("filename=");
    if (pos == std::string::npos) {
        // 尝试查找 filename*=
        pos = disposition.find("filename*=");
        if (pos == std::string::npos) {
            return "";
        }
        // TODO: 处理 RFC 2231 编码的文件名
        pos += 10;  // 长度of "filename*="
    } else {
        pos += 9;  // 长度of "filename="
    }
    
    // 跳过空白
    while (pos < disposition.length() && std::isspace(disposition[pos])) {
        pos++;
    }
    
    if (pos >= disposition.length()) {
        return "";
    }
    
    // 提取文件名
    std::string filename;
    bool inQuotes = false;
    
    if (disposition[pos] == '"') {
        inQuotes = true;
        pos++;
    }
    
    while (pos < disposition.length()) {
        if (inQuotes) {
            if (disposition[pos] == '"') {
                break;
            }
            filename += disposition[pos];
        } else {
            if (disposition[pos] == ';' || std::isspace(disposition[pos])) {
                break;
            }
            filename += disposition[pos];
        }
        pos++;
    }
    
    return filename;
}

std::string MIMEParser::getLastError() const {
    return m_lastError;
}

void MIMEParser::setLastError(const std::string& error) {
    m_lastError = error;
}

} // namespace Utils
} // namespace Core
} // namespace EmailClient

