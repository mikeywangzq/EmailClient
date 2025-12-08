/**
 * @file main.cpp
 * @brief Qt图形界面程序入口
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "gui/MainWindow.h"
#include <QApplication>
#include <QStyleFactory>
#include <QDebug>

// Qt5/Qt6兼容处理
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QTextCodec>
#endif

int main(int argc, char *argv[]) {
    // 创建应用程序实例
    QApplication app(argc, argv);
    
    // ========================================================================
    // 设置应用程序信息
    // ========================================================================
    app.setApplicationName("邮件客户端");
    app.setApplicationDisplayName("Email Client");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("SCNU");
    app.setOrganizationDomain("scnu.edu.cn");
    
    qDebug() << "======================================";
    qDebug() << "邮件客户端 v1.0.0";
    qDebug() << "Qt版本:" << qVersion();
    qDebug() << "======================================";
    
    // ========================================================================
    // 设置样式
    // ========================================================================
    // 使用Fusion样式（现代化、跨平台一致）
    QStringList availableStyles = QStyleFactory::keys();
    qDebug() << "可用样式:" << availableStyles;
    
    if (availableStyles.contains("Fusion")) {
        app.setStyle(QStyleFactory::create("Fusion"));
        qDebug() << "使用样式: Fusion";
    }
    
    // ========================================================================
    // 设置编码（仅Qt5）
    // ========================================================================
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    // Qt5需要设置编码
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));
    qDebug() << "设置编码: UTF-8 (Qt5)";
#else
    // Qt6默认使用UTF-8，无需设置
    qDebug() << "使用默认编码: UTF-8 (Qt6)";
#endif
    
    // ========================================================================
    // 创建并显示主窗口
    // ========================================================================
    MainWindow mainWindow;
    mainWindow.show();
    
    qDebug() << "主窗口已显示";
    qDebug() << "======================================";
    
    // ========================================================================
    // 进入事件循环
    // ========================================================================
    int result = app.exec();
    
    qDebug() << "======================================";
    qDebug() << "程序退出，返回码:" << result;
    qDebug() << "======================================";
    
    return result;
}
