<div align="center">

# 📧 C++ Modern Email Client

[![C++](https://img.shields.io/badge/Language-C%2B%2B11-blue.svg)](https://isocpp.org/)
[![Qt](https://img.shields.io/badge/GUI-Qt5%2FQt6-green.svg)](https://www.qt.io/)
[![Build](https://img.shields.io/badge/Build-CMake-orange.svg)](https://cmake.org/)
[![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey.svg)]()

一个轻量级、跨平台、安全的现代邮件客户端。
支持 CLI 命令行与 GUI 图形界面，内置 SSL/TLS 加密支持。

[功能特性](#-功能特性) • [快速开始](#-快速开始) • [项目截图](#-项目截图) • [技术架构](#-技术架构)

</div>

---

## ✨ 功能特性

### 🔒 安全可靠
- **SSL/TLS 加密**：基于 OpenSSL，支持 SSL 直接连接 (465/995) 和 STARTTLS 升级 (587/110)。
- **安全存储**：本地账户密码加密存储，保护用户隐私。

### 📧 协议支持
- **SMTP 发信**：支持多收件人、抄送 (CC)、密送 (BCC)、HTML/纯文本内容。
- **POP3 收信**：支持邮件列表获取、断点续传（基础）、邮件删除。
- **MIME 解析**：强大的 MIME 解析器，支持多部分邮件 (Multipart)、Base64/Quoted-Printable 解码。

### 🖥️ 双模式交互
- **CLI 命令行**：极客风格的终端界面，支持彩色输出，资源占用极低。
- **GUI 图形版**：基于 Qt 构建的现代界面，支持账号管理、邮件预览、富文本操作。

## 📸 项目截图

### 命令行界面 (CLI)
<div align="center">
<img src="docs/screenshots/cli_main.png" alt="CLI Main Menu" width="800"/>
</div>

> *注：GUI 截图即将上线，敬请期待！*

## 🚀 快速开始

### 环境要求
- **C++ 编译器**: GCC 4.8+, Clang 3.3+, MSVC 2015+
- **CMake**: 3.10 或更高版本
- **Qt**: 5.x 或 6.x (仅 GUI 版本需要)
- **OpenSSL**: 1.1 或 3.x

### 编译安装

```bash
# 1. 克隆项目
git clone https://github.com/yourusername/EmailClient.git
cd EmailClient

# 2. 创建构建目录
mkdir build && cd build

# 3. 编译 (自动检测环境)
cmake ..
make -j4
```

### 运行程序

#### 🖥️ 运行 GUI 版本
```bash
# macOS
open bin/email_client_gui.app

# Linux / Windows
./bin/email_client_gui
```

#### 💻 运行 CLI 版本
```bash
./bin/email_client
```

## 🏗️ 技术架构

项目采用模块化分层设计，核心逻辑与界面完全分离：

```text
src/
├── core/           # [核心层] 业务逻辑
│   ├── socket/     # Socket封装 (SSLSocket)
│   ├── protocol/   # 协议实现 (SMTP/POP3)
│   └── utils/      # 工具类 (Base64/MIME)
├── cli/            # [CLI层] 命令行界面
└── gui/            # [GUI层] Qt图形界面
```

## 📝 开发计划

- [x] 基础 Socket 封装与 SSL 支持
- [x] SMTP 邮件发送
- [x] POP3 邮件接收
- [x] MIME 格式解析
- [x] CLI 命令行界面
- [x] Qt GUI 图形界面
- [ ] IMAP 协议支持
- [ ] 附件管理与下载
- [ ] 本地邮件数据库

## 📄 作者

**EmailClient Team** - SCNU
