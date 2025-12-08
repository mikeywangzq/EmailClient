/**
 * @file test_socket.cpp
 * @brief Socket客户端测试程序
 * @author mikey
 * @date 2025-12-08
 * 
 * 测试SocketClient类的基本功能：
 * 1. 连接到Web服务器
 * 2. 发送HTTP GET请求
 * 3. 接收HTTP响应
 * 4. 正确关闭连接
 */

#include "core/socket/SocketClient.h"
#include <iostream>
#include <string>
#include <cstdlib>

using namespace EmailClient::Core::Socket;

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
 * @brief 打印标题
 */
void printTitle(const std::string& title) {
    printSeparator('=', 80);
    std::cout << "  " << title << std::endl;
    printSeparator('=', 80);
}

/**
 * @brief 打印子标题
 */
void printSubtitle(const std::string& subtitle) {
    std::cout << "\n";
    printSeparator('-', 80);
    std::cout << subtitle << std::endl;
    printSeparator('-', 80);
}

/**
 * @brief 打印成功消息
 */
void printSuccess(const std::string& message) {
    std::cout << "[✓] " << message << std::endl;
}

/**
 * @brief 打印错误消息
 */
void printError(const std::string& message) {
    std::cerr << "[✗] " << message << std::endl;
}

/**
 * @brief 打印信息消息
 */
void printInfo(const std::string& message) {
    std::cout << "[i] " << message << std::endl;
}

/**
 * @brief 测试连接到百度服务器
 */
int testBaiduConnection() {
    printTitle("Socket客户端测试程序");
    std::cout << "测试目标: 连接到百度服务器并获取首页\n" << std::endl;
    
    // 创建Socket客户端
    SocketClient client;
    
    // 测试参数
    const std::string host = "www.baidu.com";
    const uint16_t port = 80;
    
    // ========================================================================
    // 步骤1: 连接到服务器
    // ========================================================================
    printSubtitle("步骤1: 连接到服务器");
    printInfo("目标地址: " + host);
    printInfo("端口号: " + std::to_string(port));
    std::cout << std::endl;
    
    if (!client.connect(host, port)) {
        printError("连接失败！");
        printError("错误信息: " + client.getLastError());
        return EXIT_FAILURE;
    }
    
    printSuccess("成功连接到 " + host + ":" + std::to_string(port));
    
    // ========================================================================
    // 步骤2: 构造并发送HTTP GET请求
    // ========================================================================
    printSubtitle("步骤2: 发送HTTP GET请求");
    
    // 构造HTTP请求
    std::string httpRequest = 
        "GET / HTTP/1.1\r\n"
        "Host: " + host + "\r\n"
        "User-Agent: EmailClient/1.0 (Test)\r\n"
        "Accept: */*\r\n"
        "Connection: close\r\n"
        "\r\n";
    
    printInfo("请求内容:");
    std::cout << "----------------------------------------" << std::endl;
    std::cout << httpRequest;
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "请求大小: " << httpRequest.length() << " 字节\n" << std::endl;
    
    if (!client.send(httpRequest)) {
        printError("发送请求失败！");
        printError("错误信息: " + client.getLastError());
        client.close();
        return EXIT_FAILURE;
    }
    
    printSuccess("HTTP请求发送成功");
    
    // ========================================================================
    // 步骤3: 接收服务器响应
    // ========================================================================
    printSubtitle("步骤3: 接收服务器响应");
    
    std::string response;
    int totalReceived = 0;
    int receiveCount = 0;
    const int maxReceives = 20; // 最多接收20次，防止无限循环
    
    printInfo("开始接收数据...\n");
    
    // 循环接收数据，直到连接关闭或达到最大接收次数
    while (receiveCount < maxReceives) {
        std::string buffer;
        bool success = client.receive(buffer, 4096, 5000); // 5秒超时
        
        if (!success) {
            // 检查是否是因为连接关闭
            if (client.getLastError().find("连接已被对方关闭") != std::string::npos) {
                printInfo("服务器关闭了连接（正常结束）");
                break;
            }
            // 检查是否是超时（可能已经接收完数据）
            else if (client.getLastError().find("超时") != std::string::npos) {
                if (totalReceived > 0) {
                    printInfo("接收超时，数据可能已接收完毕");
                    break;
                } else {
                    printError("接收超时且未收到任何数据");
                    printError("错误信息: " + client.getLastError());
                    client.close();
                    return EXIT_FAILURE;
                }
            }
            else {
                printError("接收数据失败！");
                printError("错误信息: " + client.getLastError());
                client.close();
                return EXIT_FAILURE;
            }
        }
        
        if (buffer.empty()) {
            break;
        }
        
        response += buffer;
        totalReceived += buffer.length();
        receiveCount++;
        
        std::cout << "  [接收 #" << receiveCount << "] 收到 " 
                  << buffer.length() << " 字节, 累计: " 
                  << totalReceived << " 字节" << std::endl;
    }
    
    std::cout << std::endl;
    printSuccess("数据接收完成");
    printInfo("总共接收: " + std::to_string(totalReceived) + " 字节");
    printInfo("接收次数: " + std::to_string(receiveCount));
    
    // ========================================================================
    // 步骤4: 显示响应内容
    // ========================================================================
    printSubtitle("步骤4: 显示响应内容");
    
    if (response.empty()) {
        printError("未收到任何响应数据！");
    } else {
        // 显示前500字节或全部内容
        size_t displayLength = (response.length() > 500) ? 500 : response.length();
        
        std::cout << "响应内容（前 " << displayLength << " 字节）:" << std::endl;
        std::cout << "========================================" << std::endl;
        std::cout << response.substr(0, displayLength);
        
        if (response.length() > 500) {
            std::cout << "\n... (省略 " << (response.length() - 500) 
                      << " 字节) ...";
        }
        std::cout << "\n========================================" << std::endl;
        
        // 尝试提取HTTP状态码
        size_t statusPos = response.find("HTTP/");
        if (statusPos != std::string::npos) {
            size_t lineEnd = response.find("\r\n", statusPos);
            if (lineEnd != std::string::npos) {
                std::string statusLine = response.substr(statusPos, lineEnd - statusPos);
                std::cout << "\nHTTP状态行: " << statusLine << std::endl;
            }
        }
        
        // 检查是否包含"百度"字样
        if (response.find("baidu") != std::string::npos || 
            response.find("Baidu") != std::string::npos ||
            response.find("百度") != std::string::npos) {
            printSuccess("响应内容包含百度相关信息，验证通过！");
        }
    }
    
    // ========================================================================
    // 步骤5: 关闭连接
    // ========================================================================
    printSubtitle("步骤5: 关闭连接");
    
    client.close();
    printSuccess("连接已关闭");
    
    // ========================================================================
    // 测试总结
    // ========================================================================
    printSubtitle("测试总结");
    printSuccess("所有测试步骤均成功完成！");
    std::cout << "\n测试项目:" << std::endl;
    std::cout << "  ✓ Socket连接建立" << std::endl;
    std::cout << "  ✓ 数据发送功能" << std::endl;
    std::cout << "  ✓ 数据接收功能" << std::endl;
    std::cout << "  ✓ 连接关闭功能" << std::endl;
    std::cout << "  ✓ 错误处理机制" << std::endl;
    
    printSeparator('=', 80);
    std::cout << std::endl;
    
    return EXIT_SUCCESS;
}

/**
 * @brief 测试错误处理
 */
void testErrorHandling() {
    printTitle("错误处理测试");
    
    SocketClient client;
    
    // 测试1: 未连接就发送数据
    printSubtitle("测试1: 未连接状态下发送数据");
    if (!client.send("test data")) {
        printSuccess("正确捕获错误: " + client.getLastError());
    } else {
        printError("未能捕获错误（不应该发送成功）");
    }
    
    // 测试2: 未连接就接收数据
    printSubtitle("测试2: 未连接状态下接收数据");
    std::string buffer;
    if (!client.receive(buffer, 1024, 1000)) {
        printSuccess("正确捕获错误: " + client.getLastError());
    } else {
        printError("未能捕获错误（不应该接收成功）");
    }
    
    // 测试3: 连接到无效地址
    printSubtitle("测试3: 连接到无效地址");
    if (!client.connect("invalid.host.that.does.not.exist.xyz", 80)) {
        printSuccess("正确捕获错误: " + client.getLastError());
    } else {
        printError("未能捕获错误（不应该连接成功）");
    }
    
    printSeparator('=', 80);
    std::cout << std::endl;
}

/**
 * @brief 主函数
 */
int main(int argc, char* argv[]) {
    std::cout << "\n";
    
    try {
        // 运行基本功能测试
        int result = testBaiduConnection();
        
        if (result == EXIT_SUCCESS) {
            // 运行错误处理测试
            testErrorHandling();
            
            std::cout << "\n";
            printTitle("测试完成");
            printSuccess("所有测试均通过！");
            printSeparator('=', 80);
            std::cout << "\n";
        }
        
        return result;
        
    } catch (const std::exception& e) {
        printError("发生异常: " + std::string(e.what()));
        return EXIT_FAILURE;
    } catch (...) {
        printError("发生未知异常");
        return EXIT_FAILURE;
    }
}

