/**
 * @file main.cpp
 * @brief 邮件客户端主程序入口
 * 
 * 邮件客户端主程序，提供命令行交互界面。
 * 
 * 功能特性：
 *  - 多账户管理
 *  - SMTP发送邮件（支持SSL/STARTTLS）
 *  - POP3接收邮件（支持SSL）
 *  - MIME邮件解析
 *  - 配置文件管理
 *  - 密码混淆存储
 * 
 * 使用方法：
 *  ./email_client
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 * @version 0.7.0
 */

#include "cli/EmailClient.h"
#include <iostream>
#include <exception>
#include <cstdlib>

/**
 * @brief 主程序入口
 * 
 * @param argc 参数个数
 * @param argv 参数数组
 * @return int 退出码（0表示正常退出，非0表示异常）
 */
int main(int argc, char* argv[]) {
    try {
        // 设置控制台UTF-8编码（Windows系统）
        #ifdef _WIN32
            // 设置控制台代码页为UTF-8
            system("chcp 65001 > nul");
        #endif
        
        // 创建邮件客户端实例
        EmailClient client;
        
        // 运行主循环
        client.run();
        
    } catch (const std::exception& e) {
        // 捕获标准异常
        std::cerr << std::endl;
        std::cerr << "======================================" << std::endl;
        std::cerr << "程序发生错误: " << e.what() << std::endl;
        std::cerr << "======================================" << std::endl;
        return 1;
        
    } catch (...) {
        // 捕获所有其他异常
        std::cerr << std::endl;
        std::cerr << "======================================" << std::endl;
        std::cerr << "程序发生未知错误" << std::endl;
        std::cerr << "======================================" << std::endl;
        return 2;
    }
    
    // 正常退出
    return 0;
}

