/**
 * @file ComposeDialog.h
 * @brief 写邮件对话框
 * 
 * 提供图形界面用于撰写和发送邮件
 * 
 * @author EmailClient Team
 * @date 2025-12-08
 */

#ifndef COMPOSEDIALOG_H
#define COMPOSEDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QProgressBar>

// 前向声明
namespace EmailClient {
    namespace Cli {
        struct AccountConfig;
    }
}

using AccountConfig = EmailClient::Cli::AccountConfig;

/**
 * @class ComposeDialog
 * @brief 写邮件对话框类
 * 
 * 功能：
 * - 撰写新邮件
 * - 设置收件人、抄送、密送
 * - 输入验证
 * - 发送邮件（通过SMTP）
 * - 进度显示
 * 
 * 使用示例：
 * @code
 * AccountConfig *account = config.getDefaultAccount();
 * ComposeDialog dialog(account, this);
 * if (dialog.exec() == QDialog::Accepted) {
 *     // 邮件已发送
 * }
 * @endcode
 */
class ComposeDialog : public QDialog {
    Q_OBJECT

public:
    /**
     * @brief 构造函数
     * @param account 用于发送邮件的账户配置
     * @param parent 父窗口
     */
    explicit ComposeDialog(AccountConfig *account, QWidget *parent = nullptr);
    
    /**
     * @brief 析构函数
     */
    ~ComposeDialog();
    
    /**
     * @brief 设置收件人
     * @param to 收件人地址
     */
    void setTo(const QString &to);
    
    /**
     * @brief 设置主题
     * @param subject 邮件主题
     */
    void setSubject(const QString &subject);
    
    /**
     * @brief 设置正文
     * @param content 邮件正文
     */
    void setContent(const QString &content);

private slots:
    /**
     * @brief 发送按钮点击槽函数
     */
    void onSend();
    
    /**
     * @brief 取消按钮点击槽函数
     */
    void onCancel();
    
    /**
     * @brief 添加抄送按钮点击槽函数
     */
    void onAddCc();
    
    /**
     * @brief 添加密送按钮点击槽函数
     */
    void onAddBcc();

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
     * @brief 验证输入
     * @return 输入是否有效
     */
    bool validateInput();
    
    /**
     * @brief 发送邮件
     * @return 是否发送成功
     */
    bool sendMail();
    
    /**
     * @brief 验证邮箱地址格式
     * @param email 邮箱地址
     * @return 是否有效
     */
    bool validateEmail(const QString &email);
    
    /**
     * @brief 解析多个邮箱地址（用逗号或分号分隔）
     * @param emails 邮箱地址字符串
     * @return 邮箱地址列表
     */
    QStringList parseEmails(const QString &emails);

    // ========================================================================
    // UI组件
    // ========================================================================
    
    // 输入框
    QLineEdit *m_fromEdit;          ///< 发件人输入框（只读）
    QLineEdit *m_toEdit;            ///< 收件人输入框
    QLineEdit *m_ccEdit;            ///< 抄送输入框
    QLineEdit *m_bccEdit;           ///< 密送输入框
    QLineEdit *m_subjectEdit;       ///< 主题输入框
    QTextEdit *m_contentEdit;       ///< 正文编辑器
    
    // 按钮
    QPushButton *m_sendButton;      ///< 发送按钮
    QPushButton *m_cancelButton;    ///< 取消按钮
    QPushButton *m_addCcButton;     ///< 添加抄送按钮
    QPushButton *m_addBccButton;    ///< 添加密送按钮
    
    // 容器组件
    QWidget *m_ccWidget;            ///< 抄送行容器
    QWidget *m_bccWidget;           ///< 密送行容器
    
    // 进度指示
    QProgressBar *m_progressBar;    ///< 进度条
    QLabel *m_statusLabel;          ///< 状态标签
    
    // ========================================================================
    // 数据成员
    // ========================================================================
    
    AccountConfig *m_account;       ///< 账户配置指针
    bool m_ccVisible;               ///< 抄送是否可见
    bool m_bccVisible;              ///< 密送是否可见
};

#endif // COMPOSEDIALOG_H

