/**
 * @file AccountDialog.cpp
 * @brief 账户管理对话框实现
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#include "gui/AccountDialog.h"
#include "cli/ConfigManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QMessageBox>
#include <QInputDialog>
#include <QLabel>
#include <QRegularExpression>
#include <QDebug>

// ============================================================================
// 构造和析构
// ============================================================================

AccountDialog::AccountDialog(ConfigManager *config, QWidget *parent)
    : QDialog(parent)
    , m_accountList(nullptr)
    , m_addButton(nullptr)
    , m_removeButton(nullptr)
    , m_setDefaultButton(nullptr)
    , m_nameEdit(nullptr)
    , m_emailEdit(nullptr)
    , m_passwordEdit(nullptr)
    , m_typeCombo(nullptr)
    , m_customWidget(nullptr)
    , m_smtpServerEdit(nullptr)
    , m_smtpPortSpin(nullptr)
    , m_pop3ServerEdit(nullptr)
    , m_pop3PortSpin(nullptr)
    , m_smtpSSLCheck(nullptr)
    , m_pop3SSLCheck(nullptr)
    , m_saveButton(nullptr)
    , m_cancelButton(nullptr)
    , m_config(config)
    , m_selectedIndex(-1)
    , m_modified(false)
{
    setWindowTitle("账户管理");
    resize(800, 500);
    setModal(true);
    
    // 初始化邮箱类型
    m_mailTypes = {
        {"QQ邮箱", "smtp.qq.com", 587, "pop.qq.com", 995, false, true},  // 587用STARTTLS
        {"163邮箱", "smtp.163.com", 465, "pop.163.com", 995, true, true}, // 465用SSL
        {"126邮箱", "smtp.126.com", 465, "pop.126.com", 995, true, true},
        {"Gmail", "smtp.gmail.com", 587, "pop.gmail.com", 995, false, true},
        {"Outlook", "smtp-mail.outlook.com", 587, "outlook.office365.com", 995, false, true},
        {"自定义", "", 587, "", 995, false, true}
    };
    
    setupUI();
    applyStyleSheet();
    loadAccounts();
    
    qDebug() << "[AccountDialog] 对话框已创建";
}

AccountDialog::~AccountDialog() {
    qDebug() << "[AccountDialog] 对话框已销毁";
}

// ============================================================================
// UI设置
// ============================================================================

void AccountDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    
    // ========================================================================
    // 分割器（左右布局）
    // ========================================================================
    QSplitter *splitter = new QSplitter(Qt::Horizontal, this);
    
    // ========================================================================
    // 左侧：账户列表
    // ========================================================================
    QWidget *leftWidget = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftWidget);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    
    QLabel *listLabel = new QLabel("账户列表:", leftWidget);
    listLabel->setStyleSheet("font-weight: bold;");
    leftLayout->addWidget(listLabel);
    
    m_accountList = new QListWidget(leftWidget);
    m_accountList->setAlternatingRowColors(true);
    connect(m_accountList, &QListWidget::currentRowChanged,
            this, &AccountDialog::onAccountSelected);
    leftLayout->addWidget(m_accountList);
    
    // 左侧按钮
    QHBoxLayout *leftButtonLayout = new QHBoxLayout();
    
    m_addButton = new QPushButton("➕ 添加", leftWidget);
    connect(m_addButton, &QPushButton::clicked, this, &AccountDialog::onAddAccount);
    leftButtonLayout->addWidget(m_addButton);
    
    m_removeButton = new QPushButton("➖ 删除", leftWidget);
    m_removeButton->setEnabled(false);
    connect(m_removeButton, &QPushButton::clicked, this, &AccountDialog::onRemoveAccount);
    leftButtonLayout->addWidget(m_removeButton);
    
    leftLayout->addLayout(leftButtonLayout);
    
    m_setDefaultButton = new QPushButton("⭐ 设为默认", leftWidget);
    m_setDefaultButton->setEnabled(false);
    connect(m_setDefaultButton, &QPushButton::clicked, this, &AccountDialog::onSetDefault);
    leftLayout->addWidget(m_setDefaultButton);
    
    leftWidget->setMinimumWidth(200);
    leftWidget->setMaximumWidth(300);
    splitter->addWidget(leftWidget);
    
    // ========================================================================
    // 右侧：账户详情
    // ========================================================================
    QWidget *rightWidget = new QWidget(this);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(10, 0, 0, 0);
    
    QLabel *detailLabel = new QLabel("账户详情:", rightWidget);
    detailLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    rightLayout->addWidget(detailLabel);
    
    // 基本信息分组
    QGroupBox *basicGroup = new QGroupBox("基本信息", rightWidget);
    QFormLayout *basicLayout = new QFormLayout(basicGroup);
    basicLayout->setSpacing(10);
    
    m_nameEdit = new QLineEdit(basicGroup);
    m_nameEdit->setPlaceholderText("显示名称（可选）");
    basicLayout->addRow("姓名:", m_nameEdit);
    
    m_emailEdit = new QLineEdit(basicGroup);
    m_emailEdit->setPlaceholderText("example@email.com");
    basicLayout->addRow("邮箱:", m_emailEdit);
    
    m_passwordEdit = new QLineEdit(basicGroup);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText("邮箱密码或授权码");
    basicLayout->addRow("密码:", m_passwordEdit);
    
    m_typeCombo = new QComboBox(basicGroup);
    for (const auto &type : m_mailTypes) {
        m_typeCombo->addItem(type.name);
    }
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &AccountDialog::onMailTypeChanged);
    basicLayout->addRow("类型:", m_typeCombo);
    
    rightLayout->addWidget(basicGroup);
    
    // 服务器配置分组
    QGroupBox *serverGroup = new QGroupBox("服务器配置", rightWidget);
    QFormLayout *serverLayout = new QFormLayout(serverGroup);
    serverLayout->setSpacing(10);
    
    // SMTP配置
    QHBoxLayout *smtpServerLayout = new QHBoxLayout();
    m_smtpServerEdit = new QLineEdit(serverGroup);
    m_smtpServerEdit->setPlaceholderText("smtp.example.com");
    smtpServerLayout->addWidget(m_smtpServerEdit);
    m_smtpSSLCheck = new QCheckBox("SSL", serverGroup);
    m_smtpSSLCheck->setChecked(true);
    smtpServerLayout->addWidget(m_smtpSSLCheck);
    serverLayout->addRow("SMTP服务器:", smtpServerLayout);
    
    m_smtpPortSpin = new QSpinBox(serverGroup);
    m_smtpPortSpin->setRange(1, 65535);
    m_smtpPortSpin->setValue(587);
    serverLayout->addRow("SMTP端口:", m_smtpPortSpin);
    
    // POP3配置
    QHBoxLayout *pop3ServerLayout = new QHBoxLayout();
    m_pop3ServerEdit = new QLineEdit(serverGroup);
    m_pop3ServerEdit->setPlaceholderText("pop.example.com");
    pop3ServerLayout->addWidget(m_pop3ServerEdit);
    m_pop3SSLCheck = new QCheckBox("SSL", serverGroup);
    m_pop3SSLCheck->setChecked(true);
    pop3ServerLayout->addWidget(m_pop3SSLCheck);
    serverLayout->addRow("POP3服务器:", pop3ServerLayout);
    
    m_pop3PortSpin = new QSpinBox(serverGroup);
    m_pop3PortSpin->setRange(1, 65535);
    m_pop3PortSpin->setValue(995);
    serverLayout->addRow("POP3端口:", m_pop3PortSpin);
    
    rightLayout->addWidget(serverGroup);
    
    // 提示信息
    QLabel *tipLabel = new QLabel(
        "💡 <b>提示:</b> 建议使用授权码而非邮箱密码。<br>"
        "QQ邮箱、163邮箱等需要在邮箱设置中开启POP3/SMTP服务并生成授权码。",
        rightWidget);
    tipLabel->setWordWrap(true);
    tipLabel->setStyleSheet("color: #666; padding: 10px; background-color: #fffacd; border-radius: 3px;");
    rightLayout->addWidget(tipLabel);
    
    rightLayout->addStretch();
    
    splitter->addWidget(rightWidget);
    
    // 设置分割器比例
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    
    mainLayout->addWidget(splitter);
    
    // ========================================================================
    // 底部按钮
    // ========================================================================
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    
    m_saveButton = new QPushButton("💾 保存", this);
    m_saveButton->setDefault(true);
    m_saveButton->setMinimumWidth(100);
    connect(m_saveButton, &QPushButton::clicked, this, &AccountDialog::onSave);
    buttonLayout->addWidget(m_saveButton);
    
    m_cancelButton = new QPushButton("❌ 取消", this);
    m_cancelButton->setMinimumWidth(100);
    connect(m_cancelButton, &QPushButton::clicked, this, &AccountDialog::onCancel);
    buttonLayout->addWidget(m_cancelButton);
    
    mainLayout->addLayout(buttonLayout);
    
    setLayout(mainLayout);
    
    // 初始状态：禁用详情编辑
    clearAccountDetails();
}

void AccountDialog::applyStyleSheet() {
    QString styleSheet = R"(
        QDialog {
            background-color: #f5f5f5;
        }
        
        QGroupBox {
            font-weight: bold;
            border: 1px solid #d0d0d0;
            border-radius: 5px;
            margin-top: 10px;
            padding-top: 10px;
        }
        
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            padding: 0 5px;
            color: #0078d4;
        }
        
        QListWidget {
            background-color: white;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
        }
        
        QListWidget::item {
            padding: 8px;
            border-bottom: 1px solid #f0f0f0;
        }
        
        QListWidget::item:selected {
            background-color: #0078d4;
            color: white;
        }
        
        QListWidget::item:hover {
            background-color: #e5f3ff;
        }
        
        QLineEdit, QSpinBox {
            padding: 5px;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            background-color: white;
        }
        
        QLineEdit:focus, QSpinBox:focus {
            border: 2px solid #0078d4;
        }
        
        QLineEdit:disabled, QSpinBox:disabled {
            background-color: #f0f0f0;
            color: #999;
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
        
        QComboBox {
            padding: 5px;
            border: 1px solid #d0d0d0;
            border-radius: 3px;
            background-color: white;
        }
        
        QComboBox:focus {
            border: 2px solid #0078d4;
        }
    )";
    
    setStyleSheet(styleSheet);
}

// ============================================================================
// 账户管理方法
// ============================================================================

void AccountDialog::loadAccounts() {
    m_accountList->clear();
    
    std::vector<AccountConfig> accounts = m_config->getAllAccounts();
    AccountConfig* defaultAccount = m_config->getDefaultAccount();
    
    for (const auto &account : accounts) {
        QString itemText = QString::fromStdString(account.email);
        
        // 如果是默认账户，添加标记
        if (defaultAccount && account.email == defaultAccount->email) {
            itemText = "⭐ " + itemText;
        }
        
        m_accountList->addItem(itemText);
    }
    
    qDebug() << "[AccountDialog] 加载了" << accounts.size() << "个账户";
    
    // 如果有账户，选中第一个
    if (!accounts.empty()) {
        m_accountList->setCurrentRow(0);
    }
}

void AccountDialog::updateAccountDetails(const AccountConfig &account) {
    m_nameEdit->setText(QString::fromStdString(account.name));
    m_emailEdit->setText(QString::fromStdString(account.email));
    m_passwordEdit->setText(QString::fromStdString(account.password));
    
    // 根据服务器信息匹配类型
    int typeIndex = m_mailTypes.size() - 1;  // 默认为"自定义"
    for (int i = 0; i < m_mailTypes.size() - 1; ++i) {
        if (account.smtpServer == m_mailTypes[i].smtpServer.toStdString()) {
            typeIndex = i;
            break;
        }
    }
    m_typeCombo->setCurrentIndex(typeIndex);
    
    m_smtpServerEdit->setText(QString::fromStdString(account.smtpServer));
    m_smtpPortSpin->setValue(account.smtpPort);
    m_smtpSSLCheck->setChecked(account.smtpUseSSL);
    
    m_pop3ServerEdit->setText(QString::fromStdString(account.pop3Server));
    m_pop3PortSpin->setValue(account.pop3Port);
    m_pop3SSLCheck->setChecked(account.pop3UseSSL);
    
    // 启用详情编辑
    m_nameEdit->setEnabled(true);
    m_emailEdit->setEnabled(true);
    m_passwordEdit->setEnabled(true);
    m_typeCombo->setEnabled(true);
    m_smtpServerEdit->setEnabled(true);
    m_smtpPortSpin->setEnabled(true);
    m_smtpSSLCheck->setEnabled(true);
    m_pop3ServerEdit->setEnabled(true);
    m_pop3PortSpin->setEnabled(true);
    m_pop3SSLCheck->setEnabled(true);
    
    m_removeButton->setEnabled(true);
    m_setDefaultButton->setEnabled(true);
}

void AccountDialog::clearAccountDetails() {
    m_nameEdit->clear();
    m_emailEdit->clear();
    m_passwordEdit->clear();
    m_typeCombo->setCurrentIndex(0);
    m_smtpServerEdit->clear();
    m_smtpPortSpin->setValue(587);
    m_pop3ServerEdit->clear();
    m_pop3PortSpin->setValue(995);
    m_smtpSSLCheck->setChecked(true);
    m_pop3SSLCheck->setChecked(true);
    
    // 禁用详情编辑
    m_nameEdit->setEnabled(false);
    m_emailEdit->setEnabled(false);
    m_passwordEdit->setEnabled(false);
    m_typeCombo->setEnabled(false);
    m_smtpServerEdit->setEnabled(false);
    m_smtpPortSpin->setEnabled(false);
    m_smtpSSLCheck->setEnabled(false);
    m_pop3ServerEdit->setEnabled(false);
    m_pop3PortSpin->setEnabled(false);
    m_pop3SSLCheck->setEnabled(false);
    
    m_removeButton->setEnabled(false);
    m_setDefaultButton->setEnabled(false);
}

AccountConfig AccountDialog::getAccountFromUI() {
    AccountConfig account;
    
    account.name = m_nameEdit->text().toStdString();
    account.email = m_emailEdit->text().trimmed().toStdString();
    account.password = m_passwordEdit->text().toStdString();
    
    account.smtpServer = m_smtpServerEdit->text().trimmed().toStdString();
    account.smtpPort = m_smtpPortSpin->value();
    account.smtpUseSSL = m_smtpSSLCheck->isChecked();
    
    account.pop3Server = m_pop3ServerEdit->text().trimmed().toStdString();
    account.pop3Port = m_pop3PortSpin->value();
    account.pop3UseSSL = m_pop3SSLCheck->isChecked();
    
    return account;
}

void AccountDialog::saveCurrentAccount() {
    if (m_selectedIndex < 0) {
        return;
    }
    
    if (!validateAccount()) {
        return;
    }
    
    AccountConfig account = getAccountFromUI();
    
    // 更新配置
    std::vector<AccountConfig> accounts = m_config->getAllAccounts();
    if (m_selectedIndex < static_cast<int>(accounts.size())) {
        // 更新账户
        m_config->updateAccount(account);
        qDebug() << "[AccountDialog] 更新账户:" << QString::fromStdString(account.email);
    }
}

bool AccountDialog::validateAccount() {
    if (m_emailEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入邮箱地址");
        m_emailEdit->setFocus();
        return false;
    }
    
    if (!validateEmail(m_emailEdit->text())) {
        QMessageBox::warning(this, "输入错误", "邮箱地址格式不正确");
        m_emailEdit->setFocus();
        return false;
    }
    
    if (m_passwordEdit->text().isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入密码或授权码");
        m_passwordEdit->setFocus();
        return false;
    }
    
    if (m_smtpServerEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入SMTP服务器地址");
        m_smtpServerEdit->setFocus();
        return false;
    }
    
    if (m_pop3ServerEdit->text().trimmed().isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入POP3服务器地址");
        m_pop3ServerEdit->setFocus();
        return false;
    }
    
    return true;
}

bool AccountDialog::validateEmail(const QString &email) {
    QRegularExpression regex("^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\\.[a-zA-Z]{2,}$");
    return regex.match(email.trimmed()).hasMatch();
}

// ============================================================================
// 槽函数
// ============================================================================

void AccountDialog::onAddAccount() {
    qDebug() << "[AccountDialog] 添加新账户";
    
    // 保存当前账户
    if (m_selectedIndex >= 0) {
        saveCurrentAccount();
    }
    
    // 创建新账户
    AccountConfig newAccount;
    newAccount.name = "";
    newAccount.email = "";
    newAccount.password = "";
    newAccount.smtpServer = "";
    newAccount.smtpPort = 587;
    newAccount.smtpUseSSL = true;
    newAccount.pop3Server = "";
    newAccount.pop3Port = 995;
    newAccount.pop3UseSSL = true;
    
    // 清空详情并启用编辑
    m_nameEdit->clear();
    m_emailEdit->clear();
    m_passwordEdit->clear();
    m_typeCombo->setCurrentIndex(0);
    onMailTypeChanged(0);  // 自动填充QQ邮箱配置
    
    m_nameEdit->setEnabled(true);
    m_emailEdit->setEnabled(true);
    m_passwordEdit->setEnabled(true);
    m_typeCombo->setEnabled(true);
    m_smtpServerEdit->setEnabled(true);
    m_smtpPortSpin->setEnabled(true);
    m_smtpSSLCheck->setEnabled(true);
    m_pop3ServerEdit->setEnabled(true);
    m_pop3PortSpin->setEnabled(true);
    m_pop3SSLCheck->setEnabled(true);
    
    m_selectedIndex = -2;  // 特殊标记表示新账户
    m_emailEdit->setFocus();
    m_modified = true;
}

void AccountDialog::onRemoveAccount() {
    if (m_selectedIndex < 0) {
        return;
    }
    
    std::vector<AccountConfig> accounts = m_config->getAllAccounts();
    if (m_selectedIndex >= static_cast<int>(accounts.size())) {
        return;
    }
    
    QString email = QString::fromStdString(accounts[m_selectedIndex].email);
    
    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "确认删除",
        "确定要删除账户 " + email + " 吗？",
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
    );
    
    if (reply != QMessageBox::Yes) {
        return;
    }
    
    qDebug() << "[AccountDialog] 删除账户:" << email;
    
    m_config->removeAccount(accounts[m_selectedIndex].email);
    m_modified = true;
    
    loadAccounts();
    clearAccountDetails();
    m_selectedIndex = -1;
}

void AccountDialog::onSave() {
    qDebug() << "[AccountDialog] 保存所有配置";
    
    // 如果正在编辑账户，先保存
    if (m_selectedIndex == -2) {
        // 新账户
        if (!validateAccount()) {
            return;
        }
        
        AccountConfig account = getAccountFromUI();
        
        // 检查邮箱是否已存在
        AccountConfig* existing = m_config->getAccount(account.email);
        if (existing) {
            QMessageBox::warning(this, "错误", "该邮箱账户已存在");
            return;
        }
        
        m_config->addAccount(account);
        m_modified = true;
        
        qDebug() << "[AccountDialog] 添加新账户:" << QString::fromStdString(account.email);
    } else if (m_selectedIndex >= 0) {
        // 更新现有账户
        saveCurrentAccount();
    }
    
    // 保存配置文件
    if (m_modified) {
        if (m_config->saveConfig()) {
            QMessageBox::information(this, "成功", "账户配置已保存");
            accept();
        } else {
            QMessageBox::critical(this, "错误", "保存配置失败");
        }
    } else {
        accept();
    }
}

void AccountDialog::onCancel() {
    if (m_modified) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this,
            "确认取消",
            "配置已修改，确定要放弃更改吗？",
            QMessageBox::Yes | QMessageBox::No,
            QMessageBox::No
        );
        
        if (reply != QMessageBox::Yes) {
            return;
        }
    }
    
    qDebug() << "[AccountDialog] 取消配置";
    reject();
}

void AccountDialog::onAccountSelected(int index) {
    qDebug() << "[AccountDialog] 选中账户索引:" << index;
    
    // 保存上一个账户的修改
    if (m_selectedIndex >= 0 && m_selectedIndex != index) {
        saveCurrentAccount();
    }
    
    m_selectedIndex = index;
    
    if (index < 0) {
        clearAccountDetails();
        return;
    }
    
    std::vector<AccountConfig> accounts = m_config->getAllAccounts();
    if (index >= static_cast<int>(accounts.size())) {
        clearAccountDetails();
        return;
    }
    
    updateAccountDetails(accounts[index]);
}

void AccountDialog::onMailTypeChanged(int index) {
    if (index < 0 || index >= m_mailTypes.size()) {
        return;
    }
    
    const MailTypeInfo &type = m_mailTypes[index];
    
    qDebug() << "[AccountDialog] 邮箱类型改变:" << type.name;
    
    if (index == m_mailTypes.size() - 1) {
        // 自定义类型，不自动填充
        return;
    }
    
    // 自动填充服务器配置
    m_smtpServerEdit->setText(type.smtpServer);
    m_smtpPortSpin->setValue(type.smtpPort);
    m_smtpSSLCheck->setChecked(type.smtpSSL);
    
    m_pop3ServerEdit->setText(type.pop3Server);
    m_pop3PortSpin->setValue(type.pop3Port);
    m_pop3SSLCheck->setChecked(type.pop3SSL);
}

void AccountDialog::onSetDefault() {
    if (m_selectedIndex < 0) {
        return;
    }
    
    std::vector<AccountConfig> accounts = m_config->getAllAccounts();
    if (m_selectedIndex >= static_cast<int>(accounts.size())) {
        return;
    }
    
    QString email = QString::fromStdString(accounts[m_selectedIndex].email);
    
    m_config->setDefaultAccount(accounts[m_selectedIndex].email);
    m_modified = true;
    
    qDebug() << "[AccountDialog] 设置默认账户:" << email;
    
    QMessageBox::information(this, "成功", 
        "已将 " + email + " 设为默认账户");
    
    loadAccounts();
}

