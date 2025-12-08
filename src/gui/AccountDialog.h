/**
 * @file AccountDialog.h
 * @brief 账户管理对话框
 * 
 * 提供图形化界面用于管理多个邮箱账户
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef ACCOUNTDIALOG_H
#define ACCOUNTDIALOG_H

#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QStackedWidget>
#include <QCheckBox>

// 前向声明
namespace EmailClient {
    namespace Cli {
        class ConfigManager;
        struct AccountConfig;
    }
}

using ConfigManager = EmailClient::Cli::ConfigManager;
using AccountConfig = EmailClient::Cli::AccountConfig;

/**
 * @class AccountDialog
 * @brief 账户管理对话框类
 * 
 * 功能：
 * - 显示所有已配置的账户
 * - 添加新账户
 * - 删除现有账户
 * - 编辑账户信息
 * - 设置默认账户
 * - 快速配置常见邮箱（QQ、163、Gmail等）
 * 
 * 使用示例：
 * @code
 * ConfigManager config;
 * AccountDialog dialog(&config, this);
 * if (dialog.exec() == QDialog::Accepted) {
 *     // 用户保存了配置
 * }
 * @endcode
 */
class AccountDialog : public QDialog {
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param config 配置管理器指针
     * @param parent 父窗口
     */
    explicit AccountDialog(ConfigManager *config, QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~AccountDialog();

private slots:
    /**
     * @brief 添加账户按钮点击槽函数
     */
    void onAddAccount();
    
    /**
     * @brief 删除账户按钮点击槽函数
     */
    void onRemoveAccount();
    
    /**
     * @brief 保存按钮点击槽函数
     */
    void onSave();
    
    /**
     * @brief 取消按钮点击槽函数
     */
    void onCancel();
    
    /**
     * @brief 账户列表选择变化槽函数
     * @param index 选中的索引
     */
    void onAccountSelected(int index);
    
    /**
     * @brief 邮箱类型改变槽函数
     * @param index 选中的类型索引
     */
    void onMailTypeChanged(int index);
    
    /**
     * @brief 设为默认账户按钮点击槽函数
     */
    void onSetDefault();

private:
    /**
     * @brief 设置UI界面
     */
    void setupUI();
    
    /**
     * @brief 应用样式表
     */
    void applyStyleSheet();
    
    /**
     * @brief 加载所有账户到列表
     */
    void loadAccounts();
    
    /**
     * @brief 更新账户详情显示
     * @param account 账户配置
     */
    void updateAccountDetails(const AccountConfig &account);
    
    /**
     * @brief 清空账户详情
     */
    void clearAccountDetails();
    
    /**
     * @brief 从UI获取账户配置
     * @return 账户配置
     */
    AccountConfig getAccountFromUI();
    
    /**
     * @brief 保存当前编辑的账户
     */
    void saveCurrentAccount();
    
    /**
     * @brief 验证账户信息
     * @return 是否有效
     */
    bool validateAccount();
    
    /**
     * @brief 验证邮箱地址格式
     * @param email 邮箱地址
     * @return 是否有效
     */
    bool validateEmail(const QString &email);

    // ========================================================================
    // UI组件
    // ========================================================================
    
    // 左侧账户列表
    QListWidget *m_accountList;         ///< 账户列表
    QPushButton *m_addButton;           ///< 添加按钮
    QPushButton *m_removeButton;        ///< 删除按钮
    QPushButton *m_setDefaultButton;    ///< 设为默认按钮
    
    // 右侧账户详情
    QLineEdit *m_nameEdit;              ///< 姓名输入框
    QLineEdit *m_emailEdit;             ///< 邮箱地址输入框
    QLineEdit *m_passwordEdit;          ///< 密码输入框
    QComboBox *m_typeCombo;             ///< 邮箱类型下拉框
    
    // 自定义服务器配置
    QWidget *m_customWidget;            ///< 自定义配置容器
    QLineEdit *m_smtpServerEdit;        ///< SMTP服务器输入框
    QSpinBox *m_smtpPortSpin;           ///< SMTP端口输入框
    QLineEdit *m_pop3ServerEdit;        ///< POP3服务器输入框
    QSpinBox *m_pop3PortSpin;           ///< POP3端口输入框
    QCheckBox *m_smtpSSLCheck;          ///< SMTP SSL复选框
    QCheckBox *m_pop3SSLCheck;          ///< POP3 SSL复选框
    
    // 底部按钮
    QPushButton *m_saveButton;          ///< 保存按钮
    QPushButton *m_cancelButton;        ///< 取消按钮
    
    // ========================================================================
    // 数据成员
    // ========================================================================
    
    ConfigManager *m_config;            ///< 配置管理器指针
    int m_selectedIndex;                ///< 当前选中的账户索引
    bool m_modified;                    ///< 是否已修改
    
    // 邮箱类型映射
    struct MailTypeInfo {
        QString name;
        QString smtpServer;
        uint16_t smtpPort;
        QString pop3Server;
        uint16_t pop3Port;
        bool smtpSSL;
        bool pop3SSL;
    };
    
    QVector<MailTypeInfo> m_mailTypes;  ///< 邮箱类型列表
};

#endif // ACCOUNTDIALOG_H

