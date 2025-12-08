/**
 * @file ComposeDialog.cpp
 * @brief 写邮件对话框实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "gui/ComposeDialog.h"
#include "cli/ConfigManager.h"
#include "core/protocol/SMTPClient.h"
#include <QMessageBox>
#include <QProgressDialog>
#include <QApplication>
#include <QRegularExpression>
#include <QDebug>

// ============================================================================
// 构造和析构
// ============================================================================

ComposeDialog::ComposeDialog(AccountConfig *account, QWidget *parent)
    : QDialog(parent)
    , m_fromEdit(nullptr)
    , m_toEdit(nullptr)
    , m_ccEdit(nullptr)
    , m_bccEdit(nullptr)
    , m_subjectEdit(nullptr)
    , m_contentEdit(nullptr)
    , m_sendButton(nullptr)
    , m_cancelButton(nullptr)
    , m_addCcButton(nullptr)
    , m_addBccButton(nullptr)
    , m_ccWidget(nullptr)
    , m_bccWidget(nullptr)
    , m_progressBar(nullptr)
    , m_statusLabel(nullptr)
    , m_account(account)
    , m_ccVisible(false)
    , m_bccVisible(false)
{
    setWindowTitle("写邮件");
    resize(650, 550);
    setModal(true);
    
    setupUI();
    applyStyleSheet();
    
    qDebug() << "[ComposeDialog] 对话框已创建";
}

ComposeDialog::~ComposeDialog() {
    qDebug() << "[ComposeDialog] 对话框已销毁";
}

// ============================================================================
// UI设置
// ============================================================================

void ComposeDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(15, 15, 15, 15);
    
    // ========================================================================
    // 表单布局
    // ========================================================================
    QFormLayout *formLayout = new QFormLayout();
    formLayout->setSpacing(8);
    formLayout->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    
    // 发件人（只读）
    m_fromEdit = new QLineEdit(this);
    m_fromEdit->setReadOnly(true);
    if (m_account) {
        QString fromText = QString::fromStdString(m_account->name);
        if (!fromText.isEmpty()) {
            fromText += " <" + QString::fromStdString(m_account->email) + ">";
        } else {
            fromText = QString::fromStdString(m_account->email);
        }
        m_fromEdit->setText(fromText);
    }
    formLayout->addRow("发件人:", m_fromEdit);
    
    // 收件人
    m_toEdit = new QLineEdit(this);
    m_toEdit->setPlaceholderText("example@email.com (多个地址用逗号分隔)");
    formLayout->addRow("收件人:", m_toEdit);
    
    // 抄送/密送按钮行
    QHBoxLayout *ccBccButtonLayout = new QHBoxLayout();
    m_addCcButton = new QPushButton("📋 添加抄送", this);
    m_addCcButton->setMaximumWidth(120);
    m_addBccButton = new QPushButton("🔒 添加密送", this);
    m_addBccButton->setMaximumWidth(120);
    ccBccButtonLayout->addWidget(m_addCcButton);
    ccBccButtonLayout->addWidget(m_addBccButton);
    ccBccButtonLayout->addStretch();
    
    QWidget *buttonWidget = new QWidget(this);
    buttonWidget->setLayout(ccBccButtonLayout);
    formLayout->addRow("", buttonWidget);
    
    connect(m_addCcButton, &QPushButton::clicked, this, &ComposeDialog::onAddCc);
    connect(m_addBccButton, &QPushButton::clicked, this, &ComposeDialog::onAddBcc);
    
    // 抄送（默认隐藏）
    m_ccWidget = new QWidget(this);
    QHBoxLayout *ccLayout = new QHBoxLayout(m_ccWidget);
    ccLayout->setContentsMargins(0, 0, 0, 0);
    m_ccEdit = new QLineEdit(this);
    m_ccEdit->setPlaceholderText("抄送地址，多个用逗号分隔");
    ccLayout->addWidget(m_ccEdit);
    m_ccWidget->setVisible(false);
    formLayout->addRow("抄送:", m_ccWidget);
    
    // 密送（默认隐藏）
    m_bccWidget = new QWidget(this);
    QHBoxLayout *bccLayout = new QHBoxLayout(m_bccWidget);
    bccLayout->setContentsMargins(0, 0, 0, 0);
    m_bccEdit = new QLineEdit(this);
    m_bccEdit->setPlaceholderText("密送地址，多个用逗号分隔");
    bccLayout->addWidget(m_bccEdit);
    m_bccWidget->setVisible(false);
    formLayout->addRow("密送:", m_bccWidget);
    
    // 主题
    m_subjectEdit = new QLineEdit(this);
    m_subjectEdit->setPlaceholderText("邮件主题");
    formLayout->addRow("主题:", m_subjectEdit);
    
    mainLayout->addLayout(formLayout);
    
    // ========================================================================
    // 正文编辑器
    // ========================================================================
    QLabel *contentLabel = new QLabel("正文:", this);
    contentLabel->setStyleSheet("font-weight: bold;");
    mainLayout->addWidget(contentLabel);
    
    m_contentEdit = new QTextEdit(this);
    m_contentEdit->setPlaceholderText("请输入邮件内容...");
    m_contentEdit->setAcceptRichText(false);  // 纯文本模式
    m_contentEdit->setMinimumHeight(200);
    mainLayout->addWidget(m_contentEdit);
    
    // ========================================================================
    // 底部按钮
    // ========================================================================
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_sendButton = new QPushButton("✉️ 发送", this);
    m_sendButton->setDefault(true);
    m_sendButton->setMinimumWidth(100);
    connect(m_sendButton, &QPushButton::clicked, this, &ComposeDialog::onSend);
    buttonLayout->addWidget(m_sendButton);
    
    m_cancelButton = new QPushButton("❌ 取消", this);
    m_cancelButton->setMinimumWidth(100);
    connect(m_cancelButton, &QPushButton::clicked, this, &ComposeDialog::onCancel);
    buttonLayout->addWidget(m_cancelButton);
    
    mainLayout->addLayout(buttonLayout);
    
    setLayout(mainLayout);
    
    // 设置Tab顺序
    setTabOrder(m_toEdit, m_subjectEdit);
    setTabOrder(m_subjectEdit, m_contentEdit);
    setTabOrder(m_contentEdit, m_sendButton);
    setTabOrder(m_sendButton, m_cancelButton);
    
    // 默认焦点在收件人
    m_toEdit->setFocus();
}

void ComposeDialog::applyStyleSheet() {
    QString styleSheet = R"(
        QDialog {
            background-color: #f5f5f5;
        }
        
        QLineEdit {
            padding: 5px;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            background-color: white;
        }
        
        QLineEdit:focus {
            border: 2px solid #0078d4;
        }
        
        QLineEdit:read-only {
            background-color: #f0f0f0;
            color: #666;
        }
        
        QTextEdit {
            padding: 5px;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            background-color: white;
        }
        
        QTextEdit:focus {
            border: 2px solid #0078d4;
        }
        
        QPushButton {
            padding: 6px 15px;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            background-color: white;
        }
        
        QPushButton:hover {
            background-color: #e5f3ff;
            border: 1px solid #0078d4;
        }
        
        QPushButton:pressed {
            background-color: #cce4ff;
        }
        
        QPushButton:default {
            background-color: #0078d4;
            color: white;
            border: 1px solid #005a9e;
        }
        
        QPushButton:default:hover {
            background-color: #005a9e;
        }
        
        QPushButton:disabled {
            background-color: #f0f0f0;
            color: #999;
        }
        
        QLabel {
            color: #333;
        }
    )";
    
    setStyleSheet(styleSheet);
}

// ============================================================================
// 公共方法
// ============================================================================

void ComposeDialog::setTo(const QString &to) {
    m_toEdit->setText(to);
}

void ComposeDialog::setSubject(const QString &subject) {
    m_subjectEdit->setText(subject);
}

void ComposeDialog::setContent(const QString &content) {
    m_contentEdit->setPlainText(content);
}

// ============================================================================
// 槽函数
// ============================================================================

void ComposeDialog::onAddCc() {
    m_ccWidget->setVisible(true);
    m_ccVisible = true;
    m_addCcButton->setEnabled(false);
    m_ccEdit->setFocus();
    
    qDebug() << "[ComposeDialog] 显示抄送输入框";
}

void ComposeDialog::onAddBcc() {
    m_bccWidget->setVisible(true);
    m_bccVisible = true;
    m_addBccButton->setEnabled(false);
    m_bccEdit->setFocus();
    
    qDebug() << "[ComposeDialog] 显示密送输入框";
}

void ComposeDialog::onCancel() {
    // 检查是否有未保存的内容
    if (!m_toEdit->text().isEmpty() || 
        !m_subjectEdit->text().isEmpty() || 
        !m_contentEdit->toPlainText().isEmpty()) {
        
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "确认取消",
            "邮件尚未发送，确定要取消吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        
        if (reply != QMessageBox::Yes) {
            return;
        }
    }
    
    qDebug() << "[ComposeDialog] 用户取消写邮件";
    reject();
}

void ComposeDialog::onSend() {
    qDebug() << "[ComposeDialog] 开始发送邮件";
    
    // 验证输入
    if (!validateInput()) {
        return;
    }
    
    // 禁用按钮，防止重复点击
    m_sendButton->setEnabled(false);
    m_cancelButton->setEnabled(false);
    
    // 创建进度对话框
    QProgressDialog progress("正在准备发送...", "取消", 0, 5, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setValue(0);
    progress.setCancelButton(nullptr);  // 禁用取消按钮
    QApplication::processEvents();
    
    // 创建SMTP客户端
    EmailClient::Core::Protocol::SMTPClient smtp;
    
    // ========================================================================
    // 1. 连接服务器
    // ========================================================================
    progress.setLabelText("正在连接SMTP服务器...");
    progress.setValue(1);
    QApplication::processEvents();
    
    qDebug() << "[ComposeDialog] 连接到" << QString::fromStdString(m_account->smtpServer) 
             << ":" << m_account->smtpPort;
    
    if (!smtp.connect(m_account->smtpServer, m_account->smtpPort)) {
        progress.close();
        QString error = QString::fromStdString(smtp.getLastError());
        QMessageBox::critical(this, "连接失败",
            "无法连接到SMTP服务器:\n" + error);
        qDebug() << "[ComposeDialog] 连接失败:" << error;
        m_sendButton->setEnabled(true);
        m_cancelButton->setEnabled(true);
        return;
    }
    
    // ========================================================================
    // 2. 认证
    // ========================================================================
    progress.setLabelText("正在认证...");
    progress.setValue(2);
    QApplication::processEvents();
    
    qDebug() << "[ComposeDialog] 认证用户:" << QString::fromStdString(m_account->email);
    
    if (!smtp.login(m_account->email, m_account->password)) {
        progress.close();
        QString error = QString::fromStdString(smtp.getLastError());
        QMessageBox::critical(this, "认证失败",
            "邮箱认证失败:\n" + error);
        qDebug() << "[ComposeDialog] 认证失败:" << error;
        smtp.disconnect();
        m_sendButton->setEnabled(true);
        m_cancelButton->setEnabled(true);
        return;
    }
    
    // ========================================================================
    // 3. 设置邮件信息
    // ========================================================================
    progress.setLabelText("正在准备邮件...");
    progress.setValue(3);
    QApplication::processEvents();
    
    // 发件人
    smtp.setFrom(m_account->email);
    
    // 收件人
    QStringList toList = parseEmails(m_toEdit->text());
    for (const QString &to : toList) {
        smtp.addRecipient(to.toStdString());
        qDebug() << "[ComposeDialog] 添加收件人:" << to;
    }
    
    // 抄送
    if (m_ccVisible && !m_ccEdit->text().trimmed().isEmpty()) {
        QStringList ccList = parseEmails(m_ccEdit->text());
        for (const QString &cc : ccList) {
            smtp.addCc(cc.toStdString());
            qDebug() << "[ComposeDialog] 添加抄送:" << cc;
        }
    }
    
    // 密送
    if (m_bccVisible && !m_bccEdit->text().trimmed().isEmpty()) {
        QStringList bccList = parseEmails(m_bccEdit->text());
        for (const QString &bcc : bccList) {
            smtp.addBcc(bcc.toStdString());
            qDebug() << "[ComposeDialog] 添加密送:" << bcc;
        }
    }
    
    // 主题和内容
    smtp.setSubject(m_subjectEdit->text().toStdString());
    smtp.setContent(m_contentEdit->toPlainText().toStdString());
    
    // ========================================================================
    // 4. 发送邮件
    // ========================================================================
    progress.setLabelText("正在发送邮件...");
    progress.setValue(4);
    QApplication::processEvents();
    
    qDebug() << "[ComposeDialog] 发送邮件...";
    
    if (!smtp.sendMail()) {
        progress.close();
        QString error = QString::fromStdString(smtp.getLastError());
        QMessageBox::critical(this, "发送失败",
            "邮件发送失败:\n" + error);
        qDebug() << "[ComposeDialog] 发送失败:" << error;
        smtp.disconnect();
        m_sendButton->setEnabled(true);
        m_cancelButton->setEnabled(true);
        return;
    }
    
    // ========================================================================
    // 5. 完成
    // ========================================================================
    progress.setValue(5);
    smtp.disconnect();
    
    qDebug() << "[ComposeDialog] 邮件发送成功";
    
    QMessageBox::information(this, "发送成功", 
        "邮件已成功发送！\n\n"
        "收件人: " + m_toEdit->text());
    
    accept();
}

// ============================================================================
// 验证方法
// ============================================================================

bool ComposeDialog::validateInput() {
    // 检查收件人
    if (m_toEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入收件人地址");
        m_toEdit->setFocus();
        return false;
    }
    
    // 验证收件人邮箱格式
    QStringList toList = parseEmails(m_toEdit->text());
    if (toList.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "收件人地址格式不正确");
        m_toEdit->setFocus();
        return false;
    }
    
    for (const QString &email : toList) {
        if (!validateEmail(email)) {
            QMessageBox::warning(this, "输入错误", 
                "邮箱地址格式不正确:\n" + email);
            m_toEdit->setFocus();
            return false;
        }
    }
    
    // 验证抄送邮箱格式
    if (m_ccVisible && !m_ccEdit->text().trimmed().isEmpty()) {
        QStringList ccList = parseEmails(m_ccEdit->text());
        for (const QString &email : ccList) {
            if (!validateEmail(email)) {
                QMessageBox::warning(this, "输入错误", 
                    "抄送地址格式不正确:\n" + email);
                m_ccEdit->setFocus();
                return false;
            }
        }
    }
    
    // 验证密送邮箱格式
    if (m_bccVisible && !m_bccEdit->text().trimmed().isEmpty()) {
        QStringList bccList = parseEmails(m_bccEdit->text());
        for (const QString &email : bccList) {
            if (!validateEmail(email)) {
                QMessageBox::warning(this, "输入错误", 
                    "密送地址格式不正确:\n" + email);
                m_bccEdit->setFocus();
                return false;
            }
        }
    }
    
    // 检查主题
    if (m_subjectEdit->text().trimmed().isEmpty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "确认发送",
            "邮件主题为空，确定要发送吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        
        if (reply != QMessageBox::Yes) {
            m_subjectEdit->setFocus();
            return false;
        }
    }
    
    // 检查内容
    if (m_contentEdit->toPlainText().trimmed().isEmpty()) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "确认发送",
            "邮件内容为空，确定要发送吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        
        if (reply != QMessageBox::Yes) {
            m_contentEdit->setFocus();
            return false;
        }
    }
    
    return true;
}

bool ComposeDialog::validateEmail(const QString &email) {
    // 简单的邮箱格式验证
    QRegularExpression regex("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
    return regex.match(email.trimmed()).hasMatch();
}

QStringList ComposeDialog::parseEmails(const QString &emails) {
    QStringList result;
    
    // 支持逗号和分号分隔
    QString temp = emails;
    temp.replace(";", ",");
    
    QStringList parts = temp.split(",");
    
    for (const QString &part : parts) {
        QString trimmed = part.trimmed();
        if (!trimmed.isEmpty()) {
            result.append(trimmed);
        }
    }
    
    return result;
}

