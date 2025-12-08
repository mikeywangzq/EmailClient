/**
 * @file MainWindow.cpp
 * @brief 邮件客户端主窗口实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "gui/MainWindow.h"
#include "gui/ComposeDialog.h"
#include "gui/AccountDialog.h"
// #include "gui/SettingsDialog.h"     // 待实现
#include <QMessageBox>
#include <QProgressBar>
#include <QHeaderView>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QDateTime>
#include <QDebug>

// ============================================================================
// 构造和析构
// ============================================================================

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_composeDialog(nullptr)
    , m_accountDialog(nullptr)
    , m_settingsDialog(nullptr)
    , m_currentAccount(nullptr)
    , m_refreshInterval(300)        // 5分钟自动刷新
    , m_autoRefreshEnabled(true)
{
    // 加载配置
    m_config.loadConfig();
    m_currentAccount = m_config.getDefaultAccount();
    
    // 设置窗口属性
    setWindowTitle("邮件客户端 - Email Client");
    resize(1200, 700);
    setMinimumSize(800, 500);
    
    // 初始化UI
    setupUI();
    
    // 应用样式
    applyStyleSheet();
    
    // 检查账户
    if (!checkAccount()) {
        QMessageBox::information(this, "欢迎使用", 
            "欢迎使用邮件客户端！\n\n请先配置邮箱账户以开始使用。");
        // 首次使用，引导配置账户
        // onAccountSettings();  // 待AccountDialog实现后启用
    } else {
        // 自动加载邮件列表
        loadMailList();
    }
    
    // 初始化自动刷新定时器
    m_refreshTimer = new QTimer(this);
    connect(m_refreshTimer, &QTimer::timeout, this, &MainWindow::onAutoRefresh);
    if (m_autoRefreshEnabled && m_refreshInterval > 0) {
        m_refreshTimer->start(m_refreshInterval * 1000);
        qDebug() << "[MainWindow] 自动刷新已启用，间隔:" << m_refreshInterval << "秒";
    }
}

MainWindow::~MainWindow() {
    // 保存配置
    m_config.saveConfig();
    
    qDebug() << "[MainWindow] 主窗口已销毁";
}

// ============================================================================
// UI初始化
// ============================================================================

void MainWindow::setupUI() {
    createMenuBar();
    createToolBar();
    createCentralWidget();
    createStatusBar();
    connectSignalsAndSlots();
}

// ============================================================================
// 创建菜单栏
// ============================================================================

void MainWindow::createMenuBar() {
    m_menuBar = menuBar();
    
    // ========================================================================
    // 文件菜单
    // ========================================================================
    m_fileMenu = m_menuBar->addMenu("文件(&F)");
    
    // 写邮件
    m_newMailAction = new QAction(QIcon::fromTheme("mail-message-new"), "写邮件(&N)", this);
    m_newMailAction->setShortcut(QKeySequence::New);
    m_newMailAction->setStatusTip("撰写新邮件");
    m_fileMenu->addAction(m_newMailAction);
    
    // 刷新
    m_refreshAction = new QAction(QIcon::fromTheme("view-refresh"), "刷新(&R)", this);
    m_refreshAction->setShortcut(QKeySequence::Refresh);
    m_refreshAction->setStatusTip("刷新邮件列表");
    m_fileMenu->addAction(m_refreshAction);
    
    m_fileMenu->addSeparator();
    
    // 退出
    m_exitAction = new QAction(QIcon::fromTheme("application-exit"), "退出(&X)", this);
    m_exitAction->setShortcut(QKeySequence::Quit);
    m_exitAction->setStatusTip("退出程序");
    m_fileMenu->addAction(m_exitAction);
    
    // ========================================================================
    // 编辑菜单
    // ========================================================================
    m_editMenu = m_menuBar->addMenu("编辑(&E)");
    
    // 删除邮件
    m_deleteAction = new QAction(QIcon::fromTheme("edit-delete"), "删除邮件(&D)", this);
    m_deleteAction->setShortcut(QKeySequence::Delete);
    m_deleteAction->setStatusTip("删除选中的邮件");
    m_deleteAction->setEnabled(false);  // 初始禁用，选中邮件后启用
    m_editMenu->addAction(m_deleteAction);
    
    // ========================================================================
    // 工具菜单
    // ========================================================================
    m_toolsMenu = m_menuBar->addMenu("工具(&T)");
    
    // 账户设置
    m_accountAction = new QAction(QIcon::fromTheme("system-users"), "账户管理(&A)", this);
    m_accountAction->setStatusTip("管理邮箱账户");
    m_toolsMenu->addAction(m_accountAction);
    
    // 选项设置
    m_settingsAction = new QAction(QIcon::fromTheme("preferences-system"), "选项(&S)", this);
    m_settingsAction->setStatusTip("设置程序选项");
    m_toolsMenu->addAction(m_settingsAction);
    
    // ========================================================================
    // 帮助菜单
    // ========================================================================
    m_helpMenu = m_menuBar->addMenu("帮助(&H)");
    
    // 关于
    m_aboutAction = new QAction(QIcon::fromTheme("help-about"), "关于(&A)", this);
    m_aboutAction->setStatusTip("关于邮件客户端");
    m_helpMenu->addAction(m_aboutAction);
}

// ============================================================================
// 创建工具栏
// ============================================================================

void MainWindow::createToolBar() {
    m_toolBar = addToolBar("主工具栏");
    m_toolBar->setMovable(false);
    m_toolBar->setIconSize(QSize(24, 24));
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    
    // 写邮件按钮
    QAction *composeAction = m_toolBar->addAction(
        QIcon::fromTheme("mail-message-new"), "写邮件");
    composeAction->setStatusTip("撰写新邮件");
    connect(composeAction, &QAction::triggered, this, &MainWindow::onNewMail);
    
    // 刷新按钮
    QAction *refreshAction = m_toolBar->addAction(
        QIcon::fromTheme("view-refresh"), "刷新");
    refreshAction->setStatusTip("刷新邮件列表");
    connect(refreshAction, &QAction::triggered, this, &MainWindow::onRefresh);
    
    m_toolBar->addSeparator();
    
    // 删除按钮
    QAction *deleteAction = m_toolBar->addAction(
        QIcon::fromTheme("edit-delete"), "删除");
    deleteAction->setStatusTip("删除选中的邮件");
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteMail);
    
    m_toolBar->addSeparator();
    
    // 账户按钮
    QAction *accountAction = m_toolBar->addAction(
        QIcon::fromTheme("system-users"), "账户");
    accountAction->setStatusTip("管理邮箱账户");
    connect(accountAction, &QAction::triggered, this, &MainWindow::onAccountSettings);
    
    // 设置按钮
    QAction *settingsAction = m_toolBar->addAction(
        QIcon::fromTheme("preferences-system"), "设置");
    settingsAction->setStatusTip("程序设置");
    connect(settingsAction, &QAction::triggered, this, &MainWindow::onSettings);
}

// ============================================================================
// 创建中央部件
// ============================================================================

void MainWindow::createCentralWidget() {
    // 创建主分割器（水平方向）
    m_mainSplitter = new QSplitter(Qt::Horizontal, this);
    
    // 创建邮件列表
    createMailListWidget();
    
    // 创建邮件查看器
    createMailViewWidget();
    
    // 添加到分割器
    m_mainSplitter->addWidget(m_mailListWidget);
    m_mainSplitter->addWidget(m_mailViewWidget);
    
    // 设置初始大小比例（1:2）
    m_mainSplitter->setStretchFactor(0, 1);
    m_mainSplitter->setStretchFactor(1, 2);
    
    // 设置分割器大小
    QList<int> sizes;
    sizes << 350 << 700;  // 邮件列表350px，查看器700px
    m_mainSplitter->setSizes(sizes);
    
    // 设置为中央部件
    setCentralWidget(m_mainSplitter);
}

void MainWindow::createMailListWidget() {
    m_mailListWidget = new QTreeWidget(this);
    
    // 设置列
    m_mailListWidget->setColumnCount(4);
    QStringList headers;
    headers << "发件人" << "主题" << "日期" << "大小";
    m_mailListWidget->setHeaderLabels(headers);
    
    // 设置列宽
    m_mailListWidget->setColumnWidth(0, 180);
    m_mailListWidget->setColumnWidth(1, 250);
    m_mailListWidget->setColumnWidth(2, 150);
    m_mailListWidget->setColumnWidth(3, 80);
    
    // 设置属性
    m_mailListWidget->setRootIsDecorated(false);        // 不显示树形展开图标
    m_mailListWidget->setAlternatingRowColors(true);    // 交替行颜色
    m_mailListWidget->setSelectionMode(QAbstractItemView::SingleSelection);  // 单选
    m_mailListWidget->setSelectionBehavior(QAbstractItemView::SelectRows);   // 选择整行
    m_mailListWidget->setSortingEnabled(false);         // 禁用排序（保持服务器顺序）
    
    // 设置头部
    m_mailListWidget->header()->setStretchLastSection(false);
    m_mailListWidget->header()->setSectionResizeMode(QHeaderView::Interactive);
}

void MainWindow::createMailViewWidget() {
    m_mailViewWidget = new QTextBrowser(this);
    m_mailViewWidget->setReadOnly(true);
    m_mailViewWidget->setOpenExternalLinks(true);  // 允许打开外部链接
    
    // 设置默认欢迎文本
    QString welcomeHtml = R"(
        <html>
        <head>
            <style>
                body {
                    font-family: Arial, sans-serif;
                    padding: 20px;
                    color: #333;
                }
                h1 {
                    color: #0078d4;
                    border-bottom: 2px solid #0078d4;
                    padding-bottom: 10px;
                }
                p {
                    line-height: 1.6;
                }
                .tip {
                    background-color: #e5f3ff;
                    padding: 15px;
                    border-left: 4px solid #0078d4;
                    margin: 20px 0;
                }
            </style>
        </head>
        <body>
            <h1>📧 欢迎使用邮件客户端</h1>
            <p>这是一个功能完整的邮件客户端程序，支持：</p>
            <ul>
                <li>✅ SSL/TLS加密连接</li>
                <li>✅ SMTP邮件发送</li>
                <li>✅ POP3邮件接收</li>
                <li>✅ MIME邮件解析</li>
                <li>✅ 多账户管理</li>
            </ul>
            <div class="tip">
                <strong>💡 提示：</strong>
                <br>点击工具栏的 <strong>[刷新]</strong> 按钮获取邮件列表
                <br>点击 <strong>[写邮件]</strong> 按钮发送新邮件
                <br>点击 <strong>[账户]</strong> 按钮管理邮箱账户
            </div>
        </body>
        </html>
    )";
    
    m_mailViewWidget->setHtml(welcomeHtml);
}

// ============================================================================
// 创建状态栏
// ============================================================================

void MainWindow::createStatusBar() {
    m_statusBar = statusBar();
    
    // 账户信息标签（永久显示在右侧）
    m_accountLabel = new QLabel(this);
    m_accountLabel->setMinimumWidth(200);
    m_statusBar->addPermanentWidget(m_accountLabel);
    
    // 状态消息标签（左侧）
    m_statusLabel = new QLabel("就绪", this);
    m_statusBar->addWidget(m_statusLabel);
    
    // 进度条（永久显示在右侧，初始隐藏）
    m_progressBar = new QProgressBar(this);
    m_progressBar->setVisible(false);
    m_progressBar->setMaximumWidth(200);
    m_progressBar->setTextVisible(true);
    m_progressBar->setRange(0, 0);  // 不确定进度模式
    m_statusBar->addPermanentWidget(m_progressBar);
    
    // 更新账户显示
    updateAccountDisplay();
}

// ============================================================================
// 信号槽连接
// ============================================================================

void MainWindow::connectSignalsAndSlots() {
    // 菜单动作连接
    connect(m_newMailAction, &QAction::triggered, this, &MainWindow::onNewMail);
    connect(m_refreshAction, &QAction::triggered, this, &MainWindow::onRefresh);
    connect(m_deleteAction, &QAction::triggered, this, &MainWindow::onDeleteMail);
    connect(m_accountAction, &QAction::triggered, this, &MainWindow::onAccountSettings);
    connect(m_settingsAction, &QAction::triggered, this, &MainWindow::onSettings);
    connect(m_exitAction, &QAction::triggered, this, &MainWindow::onExit);
    connect(m_aboutAction, &QAction::triggered, this, &MainWindow::onAbout);
    
    // 邮件列表信号连接
    connect(m_mailListWidget, &QTreeWidget::itemClicked,
            this, &MainWindow::onMailItemClicked);
    connect(m_mailListWidget, &QTreeWidget::itemDoubleClicked,
            this, &MainWindow::onMailItemDoubleClicked);
}

// ============================================================================
// 应用样式表
// ============================================================================

void MainWindow::applyStyleSheet() {
    QString styleSheet = R"(
        QMainWindow {
            background-color: #f5f5f5;
        }
        
        QTreeWidget {
            background-color: white;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            alternate-background-color: #f9f9f9;
        }
        
        QTreeWidget::item {
            padding: 5px;
            border-bottom: 1px solid #f0f0f0;
        }
        
        QTreeWidget::item:selected {
            background-color: #0078d4;
            color: white;
        }
        
        QTreeWidget::item:hover {
            background-color: #e5f3ff;
        }
        
        QTreeWidget::item:selected:hover {
            background-color: #005a9e;
        }
        
        QHeaderView::section {
            background-color: #f0f0f0;
            padding: 5px;
            border: 1px solid #d0d0d0;
            font-weight: bold;
        }
        
        QTextBrowser {
            background-color: white;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            padding: 10px;
            font-size: 12px;
        }
        
        QToolBar {
            background-color: #f0f0f0;
            border: none;
            spacing: 3px;
            padding: 5px;
        }
        
        QToolButton {
            background-color: transparent;
            border: 1px solid transparent;
            border-radius: 3px;
            padding: 5px;
        }
        
        QToolButton:hover {
            background-color: #e5e5e5;
            border: 1px solid #d0d0d0;
        }
        
        QToolButton:pressed {
            background-color: #d0d0d0;
        }
        
        QStatusBar {
            background-color: #f0f0f0;
            border-top: 1px solid #d0d0d0;
        }
        
        QStatusBar QLabel {
            padding: 2px 10px;
        }
        
        QProgressBar {
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            text-align: center;
            background-color: white;
        }
        
        QProgressBar::chunk {
            background-color: #0078d4;
        }
    )";
    
    setStyleSheet(styleSheet);
}

// ============================================================================
// 账户管理方法
// ============================================================================

bool MainWindow::loadAccount() {
    m_currentAccount = m_config.getDefaultAccount();
    
    if (m_currentAccount) {
        updateAccountDisplay();
        updateWindowTitle();
        return true;
    }
    
    return false;
}

bool MainWindow::checkAccount() {
    if (m_config.getAccountCount() == 0) {
        return false;
    }
    
    if (!m_currentAccount) {
        m_currentAccount = m_config.getDefaultAccount();
    }
    
    return m_currentAccount != nullptr;
}

void MainWindow::updateAccountDisplay() {
    if (m_currentAccount) {
        QString accountText = QString("账户: %1 <%2>")
            .arg(QString::fromStdString(m_currentAccount->name))
            .arg(QString::fromStdString(m_currentAccount->email));
        m_accountLabel->setText(accountText);
    } else {
        m_accountLabel->setText("账户: 未配置");
    }
}

// ============================================================================
// UI更新方法
// ============================================================================

void MainWindow::updateStatusBar(const QString &message) {
    m_statusLabel->setText(message);
    qDebug() << "[MainWindow] 状态:" << message;
}

void MainWindow::showProgressBar(const QString &message) {
    m_progressBar->setVisible(true);
    m_progressBar->setRange(0, 0);  // 不确定进度模式
    updateStatusBar(message);
}

void MainWindow::hideProgressBar() {
    m_progressBar->setVisible(false);
    updateStatusBar("就绪");
}

void MainWindow::updateWindowTitle() {
    QString title = "邮件客户端";
    
    if (m_currentAccount) {
        title += QString(" - %1").arg(QString::fromStdString(m_currentAccount->email));
    }
    
    if (!m_mails.isEmpty()) {
        title += QString(" [%1封邮件]").arg(m_mails.size());
    }
    
    setWindowTitle(title);
}

// ============================================================================
// 工具方法
// ============================================================================

QString MainWindow::formatFileSize(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unitIndex = 0;
    double size = bytes;
    
    while (size >= 1024 && unitIndex < 3) {
        size /= 1024;
        unitIndex++;
    }
    
    return QString("%1 %2").arg(size, 0, 'f', 2).arg(units[unitIndex]);
}

QString MainWindow::formatDate(const QString &dateStr) {
    // 简单的日期格式化（可以根据需要改进）
    return dateStr;
}

QString MainWindow::truncateString(const QString &str, int maxLength) {
    if (str.length() <= maxLength) {
        return str;
    }
    return str.left(maxLength - 3) + "...";
}

QString MainWindow::mailToHtml(const EmailClient::Core::Protocol::MailContent& mail) {
    QString html = R"(
        <html>
        <head>
            <style>
                body {
                    font-family: Arial, sans-serif;
                    padding: 15px;
                    color: #333;
                }
                .header {
                    background-color: #f9f9f9;
                    padding: 15px;
                    border: 1px solid #e0e0e0;
                    border-radius: 5px;
                    margin-bottom: 20px;
                }
                .header-item {
                    margin: 5px 0;
                }
                .label {
                    font-weight: bold;
                    color: #0078d4;
                    display: inline-block;
                    width: 80px;
                }
                .content {
                    margin-top: 20px;
                    line-height: 1.6;
                    white-space: pre-wrap;
                }
            </style>
        </head>
        <body>
            <div class="header">
                <div class="header-item">
                    <span class="label">发件人:</span>
                    <span>%1</span>
                </div>
                <div class="header-item">
                    <span class="label">收件人:</span>
                    <span>%2</span>
                </div>
                <div class="header-item">
                    <span class="label">主题:</span>
                    <span>%3</span>
                </div>
                <div class="header-item">
                    <span class="label">日期:</span>
                    <span>%4</span>
                </div>
            </div>
            <div class="content">
                %5
            </div>
        </body>
        </html>
    )";
    
    return html
        .arg(QString::fromStdString(mail.from))
        .arg(QString::fromStdString(mail.to))
        .arg(QString::fromStdString(mail.subject))
        .arg(QString::fromStdString(mail.date))
        .arg(QString::fromStdString(mail.content).toHtmlEscaped());
}

// ============================================================================
// 邮件操作方法
// ============================================================================

bool MainWindow::loadMailList() {
    if (!checkAccount()) {
        updateStatusBar("未配置账户");
        return false;
    }
    
    qDebug() << "[MainWindow] 开始加载邮件列表";
    showProgressBar("正在连接服务器...");
    
    // 清空当前列表
    clearMailList();
    
    // 创建POP3客户端
    EmailClient::Core::Protocol::POP3Client pop3;
    
    // 连接服务器
    if (!pop3.connect(m_currentAccount->pop3Server, m_currentAccount->pop3Port)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "连接失败", 
            "无法连接到POP3服务器:\n" + error);
        qDebug() << "[MainWindow] 连接失败:" << error;
        return false;
    }
    
    // 登录认证
    updateStatusBar("正在认证...");
    if (!pop3.login(m_currentAccount->email, m_currentAccount->password)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "认证失败", 
            "邮箱认证失败:\n" + error);
        qDebug() << "[MainWindow] 认证失败:" << error;
        pop3.disconnect();
        return false;
    }
    
    // 获取邮件统计信息
    updateStatusBar("正在获取邮件列表...");
    int mailCount = 0;
    size_t totalSize = 0;
    
    if (!pop3.getMailCount(mailCount, totalSize)) {
        hideProgressBar();
        QMessageBox::critical(this, "错误", 
            "无法获取邮件统计信息:\n" + 
            QString::fromStdString(pop3.getLastError()));
        pop3.disconnect();
        return false;
    }
    
    qDebug() << "[MainWindow] 邮箱中共有" << mailCount << "封邮件";
    
    if (mailCount == 0) {
        hideProgressBar();
        updateStatusBar("邮箱为空");
        pop3.disconnect();
        
        // 显示友好提示
        m_mailViewWidget->setHtml(
            "<html><body style='padding:20px;'>"
            "<h2 style='color:#999;'>📭 邮箱为空</h2>"
            "<p>当前邮箱中没有邮件。</p>"
            "</body></html>");
        
        return true;
    }
    
    // 获取邮件列表
    std::vector<EmailClient::Core::Protocol::MailInfo> mailInfos;
    if (!pop3.listMails(mailInfos)) {
        hideProgressBar();
        QMessageBox::critical(this, "错误", 
            "无法获取邮件列表:\n" + 
            QString::fromStdString(pop3.getLastError()));
        pop3.disconnect();
        return false;
    }
    
    // 设置进度条范围
    m_progressBar->setRange(0, mailCount);
    m_progressBar->setValue(0);
    
    // 遍历获取每封邮件的基本信息
    int successCount = 0;
    for (size_t i = 0; i < mailInfos.size() && i < static_cast<size_t>(mailCount); ++i) {
        m_progressBar->setValue(i + 1);
        updateStatusBar(QString("正在加载 %1/%2...").arg(i + 1).arg(mailCount));
        
        // 获取邮件内容
        EmailClient::Core::Protocol::MailContent mail;
        if (pop3.retrieveMail(mailInfos[i].id, mail)) {
            // 添加到内部列表
            MailItem item;
            item.id = mail.id;
            item.from = QString::fromStdString(mail.from);
            item.subject = QString::fromStdString(mail.subject);
            item.date = QString::fromStdString(mail.date);
            item.size = mailInfos[i].size;
            
            m_mails.append(item);
            
            // 添加到树形控件
            QTreeWidgetItem *treeItem = new QTreeWidgetItem(m_mailListWidget);
            treeItem->setText(0, truncateString(item.from, 30));
            treeItem->setText(1, truncateString(item.subject.isEmpty() ? "(无主题)" : item.subject, 50));
            treeItem->setText(2, formatDate(item.date));
            treeItem->setText(3, formatFileSize(item.size));
            treeItem->setData(0, Qt::UserRole, item.id);
            
            // 设置工具提示
            treeItem->setToolTip(0, item.from);
            treeItem->setToolTip(1, item.subject);
            
            successCount++;
        } else {
            qDebug() << "[MainWindow] 获取邮件" << mailInfos[i].id << "失败";
        }
        
        // 保持界面响应
        QApplication::processEvents();
    }
    
    // 断开连接
    pop3.disconnect();
    
    // 更新UI
    hideProgressBar();
    updateStatusBar(QString("共 %1 封邮件").arg(successCount));
    updateWindowTitle();
    
    qDebug() << "[MainWindow] 邮件列表加载完成，成功加载" << successCount << "封";
    
    return true;
}

void MainWindow::displayMail(int mailId) {
    if (!checkAccount()) {
        return;
    }
    
    qDebug() << "[MainWindow] 显示邮件 ID:" << mailId;
    showProgressBar("正在加载邮件内容...");
    
    // 创建POP3客户端
    EmailClient::Core::Protocol::POP3Client pop3;
    
    // 连接服务器
    if (!pop3.connect(m_currentAccount->pop3Server, m_currentAccount->pop3Port)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "连接失败", "无法连接到服务器:\n" + error);
        return;
    }
    
    // 认证
    if (!pop3.login(m_currentAccount->email, m_currentAccount->password)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "认证失败", "邮箱认证失败:\n" + error);
        pop3.disconnect();
        return;
    }
    
    // 获取邮件内容
    EmailClient::Core::Protocol::MailContent mail;
    if (!pop3.retrieveMail(mailId, mail)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "加载失败", "无法获取邮件内容:\n" + error);
        pop3.disconnect();
        return;
    }
    
    pop3.disconnect();
    
    // 使用 mailToHtml 格式化显示
    QString html = mailToHtml(mail);
    m_mailViewWidget->setHtml(html);
    
    hideProgressBar();
    updateStatusBar("邮件已加载");
    
    qDebug() << "[MainWindow] 邮件内容加载完成";
}

bool MainWindow::deleteMail(int mailId) {
    if (!checkAccount()) {
        return false;
    }
    
    // 确认删除
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, 
        "确认删除", 
        "确定要从服务器永久删除这封邮件吗？\n\n此操作无法撤销！",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No  // 默认为No，更安全
    );
    
    if (reply != QMessageBox::Yes) {
        qDebug() << "[MainWindow] 用户取消删除";
        return false;
    }
    
    qDebug() << "[MainWindow] 删除邮件 ID:" << mailId;
    showProgressBar("正在删除邮件...");
    
    // 创建POP3客户端
    EmailClient::Core::Protocol::POP3Client pop3;
    
    // 连接服务器
    if (!pop3.connect(m_currentAccount->pop3Server, m_currentAccount->pop3Port)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "连接失败", "无法连接到服务器:\n" + error);
        return false;
    }
    
    // 认证
    if (!pop3.login(m_currentAccount->email, m_currentAccount->password)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "认证失败", "邮箱认证失败:\n" + error);
        pop3.disconnect();
        return false;
    }
    
    // 删除邮件
    if (!pop3.deleteMail(mailId)) {
        hideProgressBar();
        QString error = QString::fromStdString(pop3.getLastError());
        QMessageBox::critical(this, "删除失败", "无法删除邮件:\n" + error);
        pop3.disconnect();
        return false;
    }
    
    pop3.disconnect();
    
    hideProgressBar();
    updateStatusBar("邮件已删除");
    
    qDebug() << "[MainWindow] 邮件删除成功";
    
    // 显示成功消息
    QMessageBox::information(this, "删除成功", "邮件已从服务器删除");
    
    // 刷新邮件列表
    loadMailList();
    
    return true;
}

void MainWindow::clearMailList() {
    m_mailListWidget->clear();
    m_mails.clear();
    updateWindowTitle();
}

// ============================================================================
// 槽函数
// ============================================================================

void MainWindow::onNewMail() {
    qDebug() << "[MainWindow] onNewMail()";
    
    if (!checkAccount()) {
        QMessageBox::warning(this, "提示", "请先配置邮箱账户");
        return;
    }
    
    // 创建写邮件对话框
    ComposeDialog dialog(m_currentAccount, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        updateStatusBar("邮件已发送");
        qDebug() << "[MainWindow] 邮件发送成功";
    } else {
        qDebug() << "[MainWindow] 取消发送邮件";
    }
}

void MainWindow::onRefresh() {
    qDebug() << "[MainWindow] onRefresh() - 手动刷新";
    
    if (!checkAccount()) {
        QMessageBox::warning(this, "提示", "请先配置邮箱账户");
        return;
    }
    
    loadMailList();
}

void MainWindow::onDeleteMail() {
    qDebug() << "[MainWindow] onDeleteMail()";
    
    // 获取当前选中的邮件
    QTreeWidgetItem *item = m_mailListWidget->currentItem();
    
    if (!item) {
        QMessageBox::information(this, "提示", "请先选择要删除的邮件");
        return;
    }
    
    // 获取邮件ID
    int mailId = item->data(0, Qt::UserRole).toInt();
    QString subject = item->text(1);
    
    qDebug() << "[MainWindow] 准备删除邮件:" << mailId << subject;
    
    // 执行删除
    deleteMail(mailId);
}

void MainWindow::onAccountSettings() {
    qDebug() << "[MainWindow] onAccountSettings()";
    
    // 创建账户管理对话框
    AccountDialog dialog(&m_config, this);
    
    if (dialog.exec() == QDialog::Accepted) {
        // 配置已保存，重新加载账户
        bool hadAccount = (m_currentAccount != nullptr);
        m_currentAccount = m_config.getDefaultAccount();
        
        // 更新界面显示
        updateAccountDisplay();
        updateWindowTitle();
        
        if (m_currentAccount) {
            qDebug() << "[MainWindow] 账户配置已更新:" 
                     << QString::fromStdString(m_currentAccount->email);
            
            // 如果之前没有账户，现在有了，自动刷新邮件列表
            if (!hadAccount) {
                updateStatusBar("账户配置成功，正在加载邮件...");
                loadMailList();
            } else {
                // 重新加载邮件列表
                onRefresh();
            }
        } else {
            updateStatusBar("未配置账户");
            clearMailList();
        }
    }
}

void MainWindow::onSettings() {
    qDebug() << "[MainWindow] onSettings()";
    
    // TODO: 实现设置对话框
    QMessageBox::information(this, "提示", 
        "设置功能正在开发中...\n\n"
        "将在下一个版本中实现 SettingsDialog 对话框。\n\n"
        "可配置项:\n"
        "- 自动刷新间隔\n"
        "- 邮件显示选项\n"
        "- 代理设置\n"
        "- 其他选项");
}

void MainWindow::onAbout() {
    QString aboutText = 
        "<h2>邮件客户端 v0.7.0</h2>"
        "<p>功能完整的C++邮件客户端程序</p>"
        "<p><b>功能特性：</b></p>"
        "<ul>"
        "<li>✅ SSL/TLS加密支持</li>"
        "<li>✅ SMTP邮件发送</li>"
        "<li>✅ POP3邮件接收</li>"
        "<li>✅ MIME邮件解析</li>"
        "<li>✅ 多账户管理</li>"
        "<li>✅ 图形界面（Qt）</li>"
        "</ul>"
        "<p><b>技术栈：</b></p>"
        "<ul>"
        "<li>C++11</li>"
        "<li>Qt5/Qt6</li>"
        "<li>OpenSSL</li>"
        "</ul>"
        "<p>© 2025 EmailClient Team</p>";
    
    QMessageBox::about(this, "关于", aboutText);
}

void MainWindow::onExit() {
    qDebug() << "[MainWindow] onExit()";
    
    // 保存配置
    m_config.saveConfig();
    
    // 关闭窗口
    close();
}

void MainWindow::onMailItemClicked(QTreeWidgetItem *item, int column) {
    Q_UNUSED(column);
    
    if (!item) {
        m_deleteAction->setEnabled(false);
        return;
    }
    
    // 获取邮件ID（存储在第一列的隐藏数据中）
    int mailId = item->data(0, Qt::UserRole).toInt();
    QString subject = item->text(1);
    
    qDebug() << "[MainWindow] 邮件被点击, ID:" << mailId << "主题:" << subject;
    
    // 启用删除按钮
    m_deleteAction->setEnabled(true);
    
    // 显示邮件内容
    displayMail(mailId);
}

void MainWindow::onMailItemDoubleClicked(QTreeWidgetItem *item, int column) {
    Q_UNUSED(column);
    
    if (!item) {
        return;
    }
    
    int mailId = item->data(0, Qt::UserRole).toInt();
    QString subject = item->text(1);
    
    qDebug() << "[MainWindow] 邮件被双击, ID:" << mailId << "主题:" << subject;
    
    // 双击时可以打开独立窗口查看（可选功能）
    // 目前只在右侧面板显示
    displayMail(mailId);
}

void MainWindow::onSendMail() {
    onNewMail();
}

void MainWindow::onReceiveMail() {
    onRefresh();
}

void MainWindow::onAutoRefresh() {
    if (!m_autoRefreshEnabled || !checkAccount()) {
        qDebug() << "[MainWindow] 自动刷新跳过（未启用或未配置账户）";
        return;
    }
    
    qDebug() << "[MainWindow] 自动刷新触发";
    
    // 后台静默刷新（不显示进度条，避免打扰用户）
    // 可以考虑在状态栏显示一个小图标
    updateStatusBar("后台刷新中...");
    
    bool success = loadMailList();
    
    if (success) {
        qDebug() << "[MainWindow] 自动刷新完成";
    } else {
        qDebug() << "[MainWindow] 自动刷新失败";
    }
}

