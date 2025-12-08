/**
 * @file MIMEParser.h
 * @brief MIME邮件解析器
 * @author mikey
 * @date 2025-12-08
 * 
 * MIME (Multipurpose Internet Mail Extensions) 邮件格式解析器。
 * 支持解析复杂的邮件结构，包括多部分邮件、附件、HTML内容、各种编码等。
 * 
 * MIME邮件格式示例：
 * @code
 * From: sender@example.com
 * To: receiver@example.com
 * Subject: =?UTF-8?B?5rWL6K+V6YKu5Lu2?=
 * Content-Type: multipart/mixed; boundary="----=_Boundary_001"
 * 
 * ------=_Boundary_001
 * Content-Type: text/plain; charset=UTF-8
 * Content-Transfer-Encoding: base64
 * 
 * 5L2g5aW977yM5LiW55WM
 * ------=_Boundary_001
 * Content-Type: text/html; charset=UTF-8
 * 
 * <html><body><h1>Hello</h1></body></html>
 * ------=_Boundary_001
 * Content-Type: application/pdf; name="document.pdf"
 * Content-Transfer-Encoding: base64
 * Content-Disposition: attachment; filename="document.pdf"
 * 
 * JVBERi0xLjQKJeLjz9MK...
 * ------=_Boundary_001--
 * @endcode
 * 
 * 相关RFC标准：
 * - RFC 2045: MIME Part One (MIME格式)
 * - RFC 2046: MIME Part Two (媒体类型)
 * - RFC 2047: MIME Part Three (邮件头编码)
 * - RFC 2048: MIME Part Four (注册过程)
 * - RFC 2049: MIME Part Five (一致性)
 */

#ifndef MIME_PARSER_H
#define MIME_PARSER_H

#include <string>
#include <vector>
#include <map>
#include <memory>

namespace EmailClient {
namespace Core {
namespace Utils {

/**
 * @struct MIMEPart
 * @brief MIME邮件部分结构
 * 
 * 表示邮件中的一个MIME部分，可以是文本、HTML、图片、附件等。
 * 支持嵌套结构（multipart类型可以包含多个子部分）。
 */
struct MIMEPart {
    std::string contentType;           ///< 内容类型（如：text/plain, image/jpeg）
    std::string charset;               ///< 字符集（如：UTF-8, GB2312）
    std::string transferEncoding;      ///< 传输编码（如：base64, quoted-printable）
    std::string contentDisposition;    ///< 内容配置（如：inline, attachment）
    std::string filename;              ///< 文件名（用于附件）
    std::string boundary;              ///< multipart边界字符串
    std::string content;               ///< 实际内容（可能已编码）
    std::map<std::string, std::string> headers;  ///< 该部分的所有头字段
    std::vector<MIMEPart> subParts;    ///< 子部分（用于multipart类型）
    
    /**
     * @brief 默认构造函数
     */
    MIMEPart() : charset("UTF-8"), transferEncoding("7bit") {}
    
    /**
     * @brief 判断是否为multipart类型
     * @return true 如果是multipart类型
     */
    bool isMultipart() const {
        return contentType.find("multipart/") == 0;
    }
    
    /**
     * @brief 判断是否为附件
     * @return true 如果是附件
     */
    bool isAttachment() const {
        return contentDisposition.find("attachment") != std::string::npos ||
               (!filename.empty());
    }
    
    /**
     * @brief 判断是否为纯文本
     * @return true 如果是text/plain类型
     */
    bool isText() const {
        return contentType.find("text/plain") == 0;
    }
    
    /**
     * @brief 判断是否为HTML
     * @return true 如果是text/html类型
     */
    bool isHTML() const {
        return contentType.find("text/html") == 0;
    }
    
    /**
     * @brief 判断是否为图片
     * @return true 如果是image/类型
     */
    bool isImage() const {
        return contentType.find("image/") == 0;
    }
};

/**
 * @struct ParsedMail
 * @brief 解析后的邮件结构
 * 
 * 包含邮件的所有重要信息，包括头部字段、正文内容和附件列表。
 */
struct ParsedMail {
    // ========================================================================
    // 邮件头字段
    // ========================================================================
    std::string from;                  ///< 发件人
    std::string to;                    ///< 收件人
    std::string cc;                    ///< 抄送
    std::string subject;               ///< 主题
    std::string date;                  ///< 日期
    std::string messageId;             ///< 消息ID
    std::string replyTo;               ///< 回复地址
    std::map<std::string, std::string> headers;  ///< 所有头字段
    
    // ========================================================================
    // 邮件内容
    // ========================================================================
    std::string textBody;              ///< 纯文本正文
    std::string htmlBody;              ///< HTML正文
    std::vector<MIMEPart> attachments; ///< 附件列表
    std::vector<MIMEPart> inlineImages; ///< 内嵌图片列表
    
    // ========================================================================
    // MIME结构
    // ========================================================================
    std::string rawContent;            ///< 原始邮件内容
    MIMEPart rootPart;                 ///< 根MIME部分
    
    /**
     * @brief 默认构造函数
     */
    ParsedMail() {}
    
    /**
     * @brief 判断是否有附件
     * @return true 如果有附件
     */
    bool hasAttachments() const {
        return !attachments.empty();
    }
    
    /**
     * @brief 判断是否有HTML正文
     * @return true 如果有HTML正文
     */
    bool hasHTMLBody() const {
        return !htmlBody.empty();
    }
};

/**
 * @class MIMEParser
 * @brief MIME邮件解析器类
 * 
 * 提供完整的MIME邮件解析功能，支持：
 * - 多部分邮件（multipart/mixed, multipart/alternative等）
 * - 附件提取和保存
 * - 各种内容编码（Base64, Quoted-Printable）
 * - 邮件头编码解码（RFC 2047）
 * - 字符集转换
 * 
 * 使用示例：
 * @code
 * MIMEParser parser;
 * ParsedMail mail;
 * 
 * if (parser.parse(rawMailContent, mail)) {
 *     std::cout << "From: " << mail.from << std::endl;
 *     std::cout << "Subject: " << mail.subject << std::endl;
 *     std::cout << "Text Body:\n" << mail.textBody << std::endl;
 *     
 *     if (mail.hasHTMLBody()) {
 *         std::cout << "HTML Body:\n" << mail.htmlBody << std::endl;
 *     }
 *     
 *     if (mail.hasAttachments()) {
 *         std::cout << "Attachments (" << mail.attachments.size() << "):" << std::endl;
 *         for (const auto& att : mail.attachments) {
 *             std::cout << "  - " << att.filename 
 *                       << " (" << att.content.length() << " bytes)" << std::endl;
 *         }
 *     }
 * }
 * @endcode
 */
class MIMEParser {
public:
    /**
     * @brief 默认构造函数
     */
    MIMEParser();
    
    /**
     * @brief 析构函数
     */
    ~MIMEParser();
    
    // ========================================================================
    // 主要解析方法
    // ========================================================================
    
    /**
     * @brief 解析完整的邮件
     * 
     * 这是主要的入口方法，解析原始邮件内容并提取所有信息。
     * 
     * @param rawMail 原始邮件内容（包括头部和正文）
     * @param result 输出参数，解析后的邮件结构
     * @return true 解析成功
     * @return false 解析失败，可通过getLastError()获取错误信息
     * 
     * @note 会自动处理各种编码和字符集
     * @note 支持嵌套的multipart结构
     */
    bool parse(const std::string& rawMail, ParsedMail& result);
    
    // ========================================================================
    // 邮件头解析
    // ========================================================================
    
    /**
     * @brief 解析邮件头
     * 
     * 将邮件头文本解析为键值对映射。
     * 
     * @param headerText 邮件头文本
     * @return std::map<std::string, std::string> 头字段映射
     * 
     * @note 自动处理折叠的头部行
     * @note 键名转换为小写以便查找
     */
    static std::map<std::string, std::string> parseHeaders(const std::string& headerText);
    
    /**
     * @brief 获取指定的头字段值
     * 
     * @param headers 头字段映射
     * @param name 字段名（不区分大小写）
     * @return std::string 字段值，如果不存在返回空字符串
     */
    static std::string getHeader(const std::map<std::string, std::string>& headers, 
                                 const std::string& name);
    
    // ========================================================================
    // RFC 2047 邮件头编码解码
    // ========================================================================
    
    /**
     * @brief 解码RFC 2047编码的邮件头
     * 
     * 解码格式如 =?charset?encoding?encoded-text?= 的头部。
     * 
     * @param encoded 编码后的字符串
     * @return std::string 解码后的字符串
     * 
     * @note 支持Base64 (B) 和Quoted-Printable (Q) 编码
     * @note 可以处理多个连续的编码块
     * 
     * @par 示例：
     * @code
     * std::string decoded = decodeHeader("=?UTF-8?B?5rWL6K+V?=");
     * // 结果: "测试"
     * @endcode
     */
    static std::string decodeHeader(const std::string& encoded);
    
    /**
     * @brief 解码Base64编码的邮件头
     * 
     * @param encoded Base64编码的字符串
     * @return std::string 解码后的字符串
     */
    static std::string decodeBase64Header(const std::string& encoded);
    
    /**
     * @brief 解码Quoted-Printable编码的邮件头
     * 
     * @param encoded Quoted-Printable编码的字符串
     * @return std::string 解码后的字符串
     */
    static std::string decodeQuotedPrintableHeader(const std::string& encoded);
    
    // ========================================================================
    // Content-Type 解析
    // ========================================================================
    
    /**
     * @brief 解析Content-Type头字段
     * 
     * 将Content-Type字段解析为类型和参数。
     * 
     * @param contentType Content-Type字符串
     * @param type 输出参数，主类型（如：text/plain）
     * @param params 输出参数，参数映射（如：charset=UTF-8, boundary=xxx）
     * 
     * @par 示例：
     * @code
     * std::string type;
     * std::map<std::string, std::string> params;
     * parseContentType("text/plain; charset=UTF-8", type, params);
     * // type = "text/plain"
     * // params["charset"] = "UTF-8"
     * @endcode
     */
    static void parseContentType(const std::string& contentType,
                                 std::string& type,
                                 std::map<std::string, std::string>& params);
    
    // ========================================================================
    // MIME部分解析
    // ========================================================================
    
    /**
     * @brief 解析单个MIME部分
     * 
     * @param content MIME部分的完整内容（包括头和正文）
     * @param part 输出参数，解析后的MIME部分
     * @return true 解析成功
     * @return false 解析失败
     */
    bool parseMIMEPart(const std::string& content, MIMEPart& part);
    
    /**
     * @brief 解析multipart类型的MIME部分
     * 
     * @param content multipart内容
     * @param boundary 边界字符串
     * @param part 输出参数，包含所有子部分的MIME部分
     * @return true 解析成功
     * @return false 解析失败
     */
    bool parseMultipart(const std::string& content, 
                       const std::string& boundary,
                       MIMEPart& part);
    
    // ========================================================================
    // 内容编码解码
    // ========================================================================
    
    /**
     * @brief 根据编码类型解码内容
     * 
     * @param content 编码后的内容
     * @param encoding 编码类型（base64, quoted-printable, 7bit, 8bit等）
     * @return std::string 解码后的内容
     */
    static std::string decodeContent(const std::string& content,
                                     const std::string& encoding);
    
    /**
     * @brief Base64解码
     * 
     * @param content Base64编码的内容
     * @return std::string 解码后的内容
     */
    static std::string decodeBase64(const std::string& content);
    
    /**
     * @brief Quoted-Printable解码
     * 
     * @param content Quoted-Printable编码的内容
     * @return std::string 解码后的内容
     */
    static std::string decodeQuotedPrintable(const std::string& content);
    
    // ========================================================================
    // 附件处理
    // ========================================================================
    
    /**
     * @brief 从MIME部分中提取所有附件
     * 
     * 递归遍历MIME结构，提取所有标记为附件的部分。
     * 
     * @param part MIME部分
     * @param attachments 输出参数，附件列表
     * @return true 提取成功
     * @return false 提取失败
     */
    bool extractAttachments(const MIMEPart& part, 
                           std::vector<MIMEPart>& attachments);
    
    /**
     * @brief 保存附件到文件
     * 
     * @param attachment 附件MIME部分
     * @param outputDir 输出目录路径
     * @return true 保存成功
     * @return false 保存失败
     * 
     * @note 会自动解码附件内容
     * @note 如果文件已存在，会自动添加数字后缀
     */
    bool saveAttachment(const MIMEPart& attachment, 
                       const std::string& outputDir);
    
    // ========================================================================
    // 文本内容提取
    // ========================================================================
    
    /**
     * @brief 从MIME部分中提取文本正文
     * 
     * 递归遍历MIME结构，提取纯文本和HTML正文。
     * 对于multipart/alternative，优先选择text/plain。
     * 
     * @param part MIME部分
     * @param result 输出参数，提取的文本会填充到textBody和htmlBody字段
     */
    void extractTextBodies(const MIMEPart& part, ParsedMail& result);
    
    // ========================================================================
    // 错误处理
    // ========================================================================
    
    /**
     * @brief 获取最后一次操作的错误信息
     * 
     * @return std::string 错误信息描述
     */
    std::string getLastError() const;

private:
    // ========================================================================
    // 私有辅助方法
    // ========================================================================
    
    /**
     * @brief 去除字符串首尾空白字符
     * 
     * @param str 输入字符串
     * @return std::string 去除空白后的字符串
     */
    std::string trimString(const std::string& str) const;
    
    /**
     * @brief 将字符串转换为小写
     * 
     * @param str 输入字符串
     * @return std::string 小写字符串
     */
    std::string toLowerCase(const std::string& str) const;
    
    /**
     * @brief 分离邮件头和正文
     * 
     * 邮件头和正文之间用空行（\r\n\r\n）分隔。
     * 
     * @param content 完整内容
     * @param header 输出参数，邮件头
     * @param body 输出参数，邮件正文
     * @return true 分离成功
     * @return false 分离失败
     */
    bool splitHeaderAndBody(const std::string& content,
                           std::string& header,
                           std::string& body) const;
    
    /**
     * @brief 根据边界字符串分割multipart内容
     * 
     * @param content multipart内容
     * @param boundary 边界字符串
     * @return std::vector<std::string> 分割后的各个部分
     */
    std::vector<std::string> splitMultipart(const std::string& content,
                                            const std::string& boundary) const;
    
    /**
     * @brief 从Content-Disposition中提取文件名
     * 
     * @param disposition Content-Disposition字符串
     * @return std::string 文件名
     */
    std::string extractFilename(const std::string& disposition) const;
    
    /**
     * @brief 清理Base64字符串
     * 
     * 移除Base64编码中的空白字符和换行符。
     * 
     * @param base64Str Base64字符串
     * @return std::string 清理后的字符串
     */
    std::string cleanBase64String(const std::string& base64Str) const;
    
    /**
     * @brief 设置错误信息
     * 
     * @param error 错误信息
     */
    void setLastError(const std::string& error);
    
    // ========================================================================
    // 成员变量
    // ========================================================================
    
    std::string m_lastError;           ///< 最后的错误信息
};

} // namespace Utils
} // namespace Core
} // namespace EmailClient

#endif // MIME_PARSER_H

