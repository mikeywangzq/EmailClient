/**
 * @file MainWindow.h
 * @brief 邮件客户端主窗口类
 * 
 * 提供完整的图形界面，包括：
 *  - 菜单栏（文件、编辑、工具、帮助）
 *  - 工具栏（快速操作按钮）
 *  - 邮件列表（树形视图）
 *  - 邮件查看器（HTML支持）
 *  - 状态栏（账户信息、状态显示）
 *  - 自动刷新功能
 * 
 * 窗口布局：
 * @code
 * ┌─────────────────────────────────────────────────────┐
 * │  菜单栏: 文件  编辑  工具  帮助                      │
 * ├─────────────────────────────────────────────────────┤
 * │  工具栏: [写邮件] [刷新] [删除] [账户] [设置]       │
 * ├──────────────────┬──────────────────────────────────┤
 * │  邮件列表        │  邮件内容查看器                   │
 * │  (QTreeWidget)   │  (QTextBrowser)                  │
 * ├──────────────────┴──────────────────────────────────┤
 * │  状态栏: 账户信息 | 邮件统计 | 状态                 │
 * └─────────────────────────────────────────────────────┘
 * @endcode
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTreeWidget>
#include <QTextBrowser>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QSplitter>
#include <QLabel>
#include <QTimer>
#include <QProgressBar>
#include <QVector>
#include <QString>
#include "cli/ConfigManager.h"
#include "core/protocol/SMTPClient.h"
#include "core/protocol/POP3Client.h"

// 前向声明对话框类
class ComposeDialog;
class AccountDialog;
class SettingsDialog;

/**
 * @class MainWindow
 * @brief 邮件客户端主窗口类
 * 
 * 主窗口类负责整个图形界面的布局和交互逻辑。
 * 整合了配置管理、SMTP发送、POP3接收功能。
 * 
 * 使用示例：
 * @code
 * QApplication app(argc, argv);
 * MainWindow window;
 * window.show();
 * return app.exec();
 * @endcode
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param parent 父窗口指针（默认为nullptr）
     */
    explicit MainWindow(QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~MainWindow();

private slots:
    // ========================================================================
    // 菜单操作槽函数
    // ========================================================================
    
    /**
     * @brief 新建邮件（写邮件）
     */
    void onNewMail();
    
    /**
     * @brief 刷新邮件列表
     */
    void onRefresh();
    
    /**
     * @brief 删除选中的邮件
     */
    void onDeleteMail();
    
    /**
     * @brief 打开账户设置对话框
     */
    void onAccountSettings();
    
    /**
     * @brief 打开设置对话框
     */
    void onSettings();
    
    /**
     * @brief 显示关于对话框
     */
    void onAbout();
    
    /**
     * @brief 退出程序
     */
    void onExit();

    // ========================================================================
    // 邮件列表操作槽函数
    // ========================================================================
    
    /**
     * @brief 邮件列表项被点击
     * @param item 被点击的项
     * @param column 列索引
     */
    void onMailItemClicked(QTreeWidgetItem *item, int column);
    
    /**
     * @brief 邮件列表项被双击
     * @param item 被双击的项
     * @param column 列索引
     */
    void onMailItemDoubleClicked(QTreeWidgetItem *item, int column);

    // ========================================================================
    // 工具栏操作槽函数
    // ========================================================================
    
    /**
     * @brief 发送邮件按钮点击
     */
    void onSendMail();
    
    /**
     * @brief 接收邮件按钮点击
     */
    void onReceiveMail();

    // ========================================================================
    // 自动刷新槽函数
    // ========================================================================
    
    /**
     * @brief 自动刷新定时器触发
     */
    void onAutoRefresh();

private:
    // ========================================================================
    // UI初始化方法
    // ========================================================================
    
    /**
     * @brief 初始化所有UI组件
     */
    void setupUI();
    
    /**
     * @brief 创建菜单栏
     * 
     * 创建：
     *  - 文件菜单（新建、刷新、退出）
     *  - 编辑菜单（删除）
     *  - 工具菜单（账户、设置）
     *  - 帮助菜单（关于）
     */
    void createMenuBar();
    
    /**
     * @brief 创建工具栏
     * 
     * 添加常用操作快捷按钮
     */
    void createToolBar();
    
    /**
     * @brief 创建状态栏
     * 
     * 显示账户信息和状态
     */
    void createStatusBar();
    
    /**
     * @brief 创建邮件列表控件
     * 
     * 使用QTreeWidget显示邮件列表
     * 列：编号、发件人、主题、日期、大小
     */
    void createMailListWidget();
    
    /**
     * @brief 创建邮件查看器控件
     * 
     * 使用QTextBrowser显示邮件内容（支持HTML）
     */
    void createMailViewWidget();
    
    /**
     * @brief 创建中央窗口部件
     * 
     * 使用QSplitter组合邮件列表和查看器
     */
    void createCentralWidget();
    
    /**
     * @brief 连接信号和槽
     */
    void connectSignalsAndSlots();

    // ========================================================================
    // 样式设置
    // ========================================================================
    
    /**
     * @brief 应用Qt样式表
     * 
     * 美化界面，设置颜色、字体等
     */
    void applyStyleSheet();

    // ========================================================================
    // 邮件操作方法
    // ========================================================================
    
    /**
     * @brief 加载邮件列表
     * 
     * 连接POP3服务器，获取邮件列表并显示
     * @return true 加载成功
     * @return false 加载失败
     */
    bool loadMailList();
    
    /**
     * @brief 显示指定邮件
     * @param mailId 邮件编号
     */
    void displayMail(int mailId);
    
    /**
     * @brief 删除指定邮件
     * @param mailId 邮件编号
     * @return true 删除成功
     * @return false 删除失败
     */
    bool deleteMail(int mailId);
    
    /**
     * @brief 清空邮件列表显示
     */
    void clearMailList();

    // ========================================================================
    // 账户管理方法
    // ========================================================================
    
    /**
     * @brief 加载当前账户配置
     * @return true 加载成功
     * @return false 加载失败
     */
    bool loadAccount();
    
    /**
     * @brief 检查是否有可用账户
     * @return true 有可用账户
     * @return false 无账户，需要配置
     */
    bool checkAccount();
    
    /**
     * @brief 更新状态栏的账户显示
     */
    void updateAccountDisplay();

    // ========================================================================
    // UI更新方法
    // ========================================================================
    
    /**
     * @brief 更新状态栏消息
     * @param message 状态消息
     */
    void updateStatusBar(const QString &message);
    
    /**
     * @brief 显示进度条
     * @param message 进度消息
     */
    void showProgressBar(const QString &message);
    
    /**
     * @brief 隐藏进度条
     */
    void hideProgressBar();
    
    /**
     * @brief 更新窗口标题
     */
    void updateWindowTitle();

    // ========================================================================
    // 工具方法
    // ========================================================================
    
    /**
     * @brief 格式化文件大小
     * @param bytes 字节数
     * @return QString 格式化后的大小
     */
    QString formatFileSize(size_t bytes);
    
    /**
     * @brief 格式化日期时间
     * @param dateStr 日期字符串
     * @return QString 格式化后的日期
     */
    QString formatDate(const QString &dateStr);
    
    /**
     * @brief 截断字符串
     * @param str 输入字符串
     * @param maxLength 最大长度
     * @return QString 截断后的字符串
     */
    QString truncateString(const QString &str, int maxLength);
    
    /**
     * @brief 将邮件内容转换为HTML显示
     * @param mail 邮件内容
     * @return QString HTML格式的邮件
     */
    QString mailToHtml(const EmailClient::Core::Protocol::MailContent& mail);

    // ========================================================================
    // UI组件成员变量
    // ========================================================================
    
    // 菜单栏
    QMenuBar *m_menuBar;                ///< 菜单栏
    
    // 菜单
    QMenu *m_fileMenu;                  ///< 文件菜单
    QMenu *m_editMenu;                  ///< 编辑菜单
    QMenu *m_toolsMenu;                 ///< 工具菜单
    QMenu *m_helpMenu;                  ///< 帮助菜单
    
    // 动作
    QAction *m_newMailAction;           ///< 新建邮件动作
    QAction *m_refreshAction;           ///< 刷新动作
    QAction *m_deleteAction;            ///< 删除动作
    QAction *m_accountAction;           ///< 账户设置动作
    QAction *m_settingsAction;          ///< 设置动作
    QAction *m_exitAction;              ///< 退出动作
    QAction *m_aboutAction;             ///< 关于动作
    
    // 工具栏
    QToolBar *m_toolBar;                ///< 工具栏
    
    // 状态栏
    QStatusBar *m_statusBar;            ///< 状态栏
    QLabel *m_accountLabel;             ///< 账户信息标签
    QLabel *m_statusLabel;              ///< 状态信息标签
    QProgressBar *m_progressBar;        ///< 进度条
    
    // 分割器
    QSplitter *m_mainSplitter;          ///< 主分割器（左右分栏）
    
    // 邮件列表
    QTreeWidget *m_mailListWidget;      ///< 邮件列表树形控件
    
    // 邮件查看器
    QTextBrowser *m_mailViewWidget;     ///< 邮件内容查看器（支持HTML）
    
    // 对话框
    ComposeDialog *m_composeDialog;     ///< 写邮件对话框
    AccountDialog *m_accountDialog;     ///< 账户设置对话框
    SettingsDialog *m_settingsDialog;   ///< 设置对话框

    // ========================================================================
    // 配置和客户端成员变量
    // ========================================================================
    
    ConfigManager m_config;             ///< 配置管理器
    AccountConfig *m_currentAccount;    ///< 当前使用的账户

    // ========================================================================
    // 邮件数据
    // ========================================================================
    
    /**
     * @struct MailItem
     * @brief 邮件列表项数据结构
     */
    struct MailItem {
        int id;                         ///< 邮件编号
        QString from;                   ///< 发件人
        QString subject;                ///< 主题
        QString date;                   ///< 日期
        size_t size;                    ///< 大小（字节）
        
        MailItem() : id(0), size(0) {}
    };
    
    QVector<MailItem> m_mails;          ///< 邮件列表缓存

    // ========================================================================
    // 自动刷新
    // ========================================================================
    
    QTimer *m_refreshTimer;             ///< 自动刷新定时器
    int m_refreshInterval;              ///< 刷新间隔（秒，0表示禁用）
    bool m_autoRefreshEnabled;          ///< 是否启用自动刷新
};

#endif // MAINWINDOW_H

