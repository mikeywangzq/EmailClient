/**
 * @file test_ssl.cpp
 * @brief SSL/TLS连接测试程序
 * 
 * 测试SSLSocket的各种功能：
 *  - 直接SSL连接（SMTP 465、POP3 995）
 *  - STARTTLS升级（SMTP 587）
 *  - 数据传输
 *  - 错误处理
 * 
 * 依赖：OpenSSL库
 * 
 * 编译：
 *   g++ -std=c++11 test_ssl.cpp ../src/core/socket/SSLSocket.cpp -lssl -lcrypto -o test_ssl
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

/*
 * ============================================================================
 * SSL/TLS测试说明
 * ============================================================================
 * 
 * 1. 依赖库安装：
 *    - Linux:   sudo apt-get install libssl-dev
 *    - macOS:   brew install openssl
 *    - Windows: vcpkg install openssl
 * 
 * 2. 测试服务器：
 *    - SMTP 465: smtp.qq.com, smtp.gmail.com (直接SSL)
 *    - SMTP 587: smtp.qq.com (STARTTLS)
 *    - POP3 995: pop.qq.com (直接SSL)
 * 
 * 3. 证书验证：
 *    - 测试环境：关闭验证 setVerifyPeer(false)
 *    - 生产环境：开启验证 setVerifyPeer(true)
 * 
 * 4. 常见问题：
 *    - 连接超时：检查网络和防火墙设置
 *    - 证书错误：使用 setVerifyPeer(false) 跳过验证
 *    - 握手失败：检查OpenSSL版本和协议支持
 * 
 * ============================================================================
 */

#include <iostream>
#include <string>
#include <cstring>
#include "../src/core/socket/SSLSocket.h"

// ============================================================================
// 函数声明
// ============================================================================

void printSeparator();
void printTestHeader(const std::string& testName);
void testDirectSSL_SMTP();
void testDirectSSL_POP3();
void testSTARTTLS_SMTP();
void testDataTransfer();
void testErrorHandling();
void testConnectionStates();

// ============================================================================
// 主函数
// ============================================================================

int main() {
    std::cout << "======================================================================" << std::endl;
    std::cout << "  SSL/TLS加密连接测试程序" << std::endl;
    std::cout << "======================================================================" << std::endl;
    std::cout << std::endl;
    
    std::cout << "OpenSSL版本: " << OPENSSL_VERSION_TEXT << std::endl;
    std::cout << std::endl;
    
    std::cout << "本测试程序将测试以下功能：" << std::endl;
    std::cout << "  1. 直接SSL连接（SMTP 465端口）" << std::endl;
    std::cout << "  2. 直接SSL连接（POP3 995端口）" << std::endl;
    std::cout << "  3. STARTTLS升级（SMTP 587端口）" << std::endl;
    std::cout << "  4. SSL数据传输" << std::endl;
    std::cout << "  5. 错误处理" << std::endl;
    std::cout << "  6. 连接状态管理" << std::endl;
    std::cout << std::endl;
    
    // 运行所有测试
    testDirectSSL_SMTP();
    testDirectSSL_POP3();
    testSTARTTLS_SMTP();
    testDataTransfer();
    testErrorHandling();
    testConnectionStates();
    
    std::cout << "\n======================================================================" << std::endl;
    std::cout << "  所有测试完成！" << std::endl;
    std::cout << "======================================================================" << std::endl;
    
    return 0;
}

// ============================================================================
// 测试函数实现
// ============================================================================

/**
 * @brief 测试1：直接SSL连接到SMTP服务器（端口465）
 */
void testDirectSSL_SMTP() {
    printTestHeader("测试1：直接SSL连接 - SMTP 465端口");
    
    std::cout << "连接到: smtp.qq.com:465" << std::endl;
    std::cout << "模式: 直接SSL（无STARTTLS）" << std::endl;
    std::cout << std::endl;
    
    SSLSocket sslSock;
    
    // 关闭证书验证（测试环境）
    sslSock.setVerifyPeer(false);
    
    std::cout << "开始连接..." << std::endl;
    
    // 连接到QQ SMTP服务器（直接SSL）
    if (sslSock.connect("smtp.qq.com", 465, true)) {
        std::cout << "✓ SSL连接成功" << std::endl;
        std::cout << "✓ SSL握手完成" << std::endl;
        std::cout << std::endl;
        
        // 读取服务器欢迎消息（220响应）
        std::cout << "等待服务器欢迎消息..." << std::endl;
        char buffer[1024] = {0};
        int received = sslSock.receive(buffer, sizeof(buffer) - 1);
        
        if (received > 0) {
            buffer[received] = '\0';
            std::cout << "✓ 接收到 " << received << " 字节" << std::endl;
            std::cout << "服务器响应: " << buffer;
            
            if (buffer[received - 1] != '\n') {
                std::cout << std::endl;
            }
        } else {
            std::cout << "✗ 未接收到数据" << std::endl;
        }
        
        std::cout << std::endl;
        std::cout << "关闭连接..." << std::endl;
        sslSock.close();
        std::cout << "✓ 连接已关闭" << std::endl;
        
    } else {
        std::cout << "✗ SSL连接失败" << std::endl;
        std::cout << "错误: " << sslSock.getLastError() << std::endl;
        std::cout << std::endl;
        std::cout << "提示：" << std::endl;
        std::cout << "  - 检查网络连接" << std::endl;
        std::cout << "  - 检查防火墙设置" << std::endl;
        std::cout << "  - 确认OpenSSL已正确安装" << std::endl;
    }
}

/**
 * @brief 测试2：直接SSL连接到POP3服务器（端口995）
 */
void testDirectSSL_POP3() {
    printTestHeader("测试2：直接SSL连接 - POP3 995端口");
    
    std::cout << "连接到: pop.qq.com:995" << std::endl;
    std::cout << "模式: 直接SSL（无STARTTLS）" << std::endl;
    std::cout << std::endl;
    
    SSLSocket sslSock;
    sslSock.setVerifyPeer(false);
    
    std::cout << "开始连接..." << std::endl;
    
    if (sslSock.connect("pop.qq.com", 995, true)) {
        std::cout << "✓ SSL连接成功" << std::endl;
        std::cout << "✓ SSL握手完成" << std::endl;
        std::cout << std::endl;
        
        // 读取服务器欢迎消息（+OK响应）
        std::cout << "等待服务器欢迎消息..." << std::endl;
        char buffer[1024] = {0};
        int received = sslSock.receive(buffer, sizeof(buffer) - 1);
        
        if (received > 0) {
            buffer[received] = '\0';
            std::cout << "✓ 接收到 " << received << " 字节" << std::endl;
            std::cout << "服务器响应: " << buffer;
            
            if (buffer[received - 1] != '\n') {
                std::cout << std::endl;
            }
        } else {
            std::cout << "✗ 未接收到数据" << std::endl;
        }
        
        std::cout << std::endl;
        std::cout << "关闭连接..." << std::endl;
        sslSock.close();
        std::cout << "✓ 连接已关闭" << std::endl;
        
    } else {
        std::cout << "✗ SSL连接失败" << std::endl;
        std::cout << "错误: " << sslSock.getLastError() << std::endl;
    }
}

/**
 * @brief 测试3：STARTTLS升级测试（SMTP 587端口）
 */
void testSTARTTLS_SMTP() {
    printTestHeader("测试3：STARTTLS升级 - SMTP 587端口");
    
    std::cout << "连接到: smtp.qq.com:587" << std::endl;
    std::cout << "模式: 先明文连接，后升级为SSL" << std::endl;
    std::cout << std::endl;
    
    SSLSocket sslSock;
    sslSock.setVerifyPeer(false);
    
    // 第1步：明文连接
    std::cout << "步骤1: 建立明文连接..." << std::endl;
    if (!sslSock.connect("smtp.qq.com", 587, false)) {
        std::cout << "✗ 连接失败: " << sslSock.getLastError() << std::endl;
        return;
    }
    std::cout << "✓ 明文连接成功" << std::endl;
    std::cout << std::endl;
    
    // 第2步：读取欢迎消息
    std::cout << "步骤2: 接收服务器欢迎消息（220）..." << std::endl;
    char buffer[2048] = {0};
    int received = sslSock.receive(buffer, sizeof(buffer) - 1);
    if (received > 0) {
        buffer[received] = '\0';
        std::cout << "✓ 收到: " << buffer;
    } else {
        std::cout << "✗ 未收到响应" << std::endl;
        sslSock.close();
        return;
    }
    std::cout << std::endl;
    
    // 第3步：发送EHLO
    std::cout << "步骤3: 发送EHLO命令..." << std::endl;
    if (!sslSock.send("EHLO client\r\n")) {
        std::cout << "✗ 发送失败" << std::endl;
        sslSock.close();
        return;
    }
    std::cout << "✓ EHLO发送成功" << std::endl;
    
    memset(buffer, 0, sizeof(buffer));
    received = sslSock.receive(buffer, sizeof(buffer) - 1);
    if (received > 0) {
        buffer[received] = '\0';
        std::cout << "✓ 收到250响应（前100字符）: " 
                  << std::string(buffer, std::min(100, received)) << "..." << std::endl;
    }
    std::cout << std::endl;
    
    // 第4步：发送STARTTLS
    std::cout << "步骤4: 发送STARTTLS命令..." << std::endl;
    if (!sslSock.send("STARTTLS\r\n")) {
        std::cout << "✗ 发送失败" << std::endl;
        sslSock.close();
        return;
    }
    std::cout << "✓ STARTTLS发送成功" << std::endl;
    
    memset(buffer, 0, sizeof(buffer));
    received = sslSock.receive(buffer, sizeof(buffer) - 1);
    if (received > 0) {
        buffer[received] = '\0';
        std::cout << "✓ 收到220响应: " << buffer;
    } else {
        std::cout << "✗ 未收到响应" << std::endl;
        sslSock.close();
        return;
    }
    std::cout << std::endl;
    
    // 第5步：升级为SSL
    std::cout << "步骤5: 升级为SSL连接..." << std::endl;
    if (sslSock.upgradeToSSL()) {
        std::cout << "✓ STARTTLS升级成功！" << std::endl;
        std::cout << "✓ 现在使用SSL加密通信" << std::endl;
        std::cout << std::endl;
        
        // 第6步：SSL连接后重新发送EHLO
        std::cout << "步骤6: SSL加密后重新发送EHLO..." << std::endl;
        if (sslSock.send("EHLO client\r\n")) {
            std::cout << "✓ 加密EHLO发送成功" << std::endl;
            
            memset(buffer, 0, sizeof(buffer));
            received = sslSock.receive(buffer, sizeof(buffer) - 1);
            if (received > 0) {
                buffer[received] = '\0';
                std::cout << "✓ 收到加密的250响应（前100字符）: " 
                          << std::string(buffer, std::min(100, received)) << "..." << std::endl;
            }
        }
        
    } else {
        std::cout << "✗ STARTTLS升级失败" << std::endl;
        std::cout << "错误: " << sslSock.getLastError() << std::endl;
    }
    
    std::cout << std::endl;
    std::cout << "关闭连接..." << std::endl;
    sslSock.close();
    std::cout << "✓ 连接已关闭" << std::endl;
}

/**
 * @brief 测试4：SSL数据传输测试
 */
void testDataTransfer() {
    printTestHeader("测试4：SSL数据传输测试");
    
    std::cout << "连接到: smtp.gmail.com:465" << std::endl;
    std::cout << "测试: 发送和接收多个命令" << std::endl;
    std::cout << std::endl;
    
    SSLSocket sslSock;
    sslSock.setVerifyPeer(false);
    
    std::cout << "连接到服务器..." << std::endl;
    if (!sslSock.connect("smtp.gmail.com", 465, true)) {
        std::cout << "✗ 连接失败: " << sslSock.getLastError() << std::endl;
        std::cout << "（Gmail可能需要更长的连接时间或被防火墙阻止）" << std::endl;
        return;
    }
    std::cout << "✓ SSL连接成功" << std::endl;
    std::cout << std::endl;
    
    char buffer[2048] = {0};
    
    // 接收欢迎消息
    std::cout << "1. 接收欢迎消息..." << std::endl;
    int received = sslSock.receive(buffer, sizeof(buffer) - 1);
    if (received > 0) {
        std::cout << "   ✓ 接收 " << received << " 字节: " 
                  << std::string(buffer, std::min(50, received)) << "..." << std::endl;
    }
    std::cout << std::endl;
    
    // 发送EHLO
    std::cout << "2. 发送EHLO命令..." << std::endl;
    std::string command = "EHLO test.client\r\n";
    if (sslSock.send(command)) {
        std::cout << "   ✓ 发送成功: " << command.length() << " 字节" << std::endl;
        
        memset(buffer, 0, sizeof(buffer));
        received = sslSock.receive(buffer, sizeof(buffer) - 1);
        if (received > 0) {
            std::cout << "   ✓ 接收响应: " << received << " 字节" << std::endl;
        }
    } else {
        std::cout << "   ✗ 发送失败: " << sslSock.getLastError() << std::endl;
    }
    std::cout << std::endl;
    
    // 发送QUIT
    std::cout << "3. 发送QUIT命令..." << std::endl;
    command = "QUIT\r\n";
    if (sslSock.send(command)) {
        std::cout << "   ✓ 发送成功" << std::endl;
        
        memset(buffer, 0, sizeof(buffer));
        received = sslSock.receive(buffer, sizeof(buffer) - 1);
        if (received > 0) {
            buffer[received] = '\0';
            std::cout << "   ✓ 服务器响应: " << buffer;
        }
    }
    std::cout << std::endl;
    
    std::cout << "关闭连接..." << std::endl;
    sslSock.close();
    std::cout << "✓ 测试完成" << std::endl;
}

/**
 * @brief 测试5：错误处理测试
 */
void testErrorHandling() {
    printTestHeader("测试5：错误处理测试");
    
    SSLSocket sslSock;
    
    std::cout << "测试1: 连接到无效主机..." << std::endl;
    if (!sslSock.connect("invalid.host.example", 465, true)) {
        std::cout << "✓ 正确捕获错误" << std::endl;
        std::cout << "   错误信息: " << sslSock.getLastError() << std::endl;
    }
    std::cout << std::endl;
    
    std::cout << "测试2: 未连接时发送数据..." << std::endl;
    if (!sslSock.send("TEST\r\n")) {
        std::cout << "✓ 正确捕获错误" << std::endl;
        std::cout << "   错误信息: " << sslSock.getLastError() << std::endl;
    }
    std::cout << std::endl;
    
    std::cout << "测试3: 未连接时接收数据..." << std::endl;
    char buffer[100];
    if (sslSock.receive(buffer, sizeof(buffer)) < 0) {
        std::cout << "✓ 正确捕获错误" << std::endl;
        std::cout << "   错误信息: " << sslSock.getLastError() << std::endl;
    }
    std::cout << std::endl;
    
    std::cout << "✓ 错误处理测试完成" << std::endl;
}

/**
 * @brief 测试6：连接状态管理测试
 */
void testConnectionStates() {
    printTestHeader("测试6：连接状态管理测试");
    
    SSLSocket sslSock;
    
    std::cout << "初始状态: " << (sslSock.isConnected() ? "已连接" : "未连接") << std::endl;
    std::cout << "✓ 期望：未连接" << std::endl;
    std::cout << std::endl;
    
    std::cout << "连接到服务器..." << std::endl;
    sslSock.setVerifyPeer(false);
    if (sslSock.connect("smtp.qq.com", 465, true)) {
        std::cout << "连接后状态: " << (sslSock.isConnected() ? "已连接" : "未连接") << std::endl;
        std::cout << "✓ 期望：已连接" << std::endl;
        std::cout << std::endl;
        
        std::cout << "关闭连接..." << std::endl;
        sslSock.close();
        std::cout << "关闭后状态: " << (sslSock.isConnected() ? "已连接" : "未连接") << std::endl;
        std::cout << "✓ 期望：未连接" << std::endl;
    } else {
        std::cout << "✗ 连接失败，跳过状态测试" << std::endl;
    }
    std::cout << std::endl;
    
    std::cout << "✓ 连接状态管理测试完成" << std::endl;
}

// ============================================================================
// 辅助函数
// ============================================================================

/**
 * @brief 打印分隔线
 */
void printSeparator() {
    std::cout << std::string(70, '=') << std::endl;
}

/**
 * @brief 打印测试标题
 */
void printTestHeader(const std::string& testName) {
    std::cout << "\n";
    printSeparator();
    std::cout << "  " << testName << std::endl;
    printSeparator();
    std::cout << std::endl;
}

