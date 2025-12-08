# 邮件客户端项目

## 项目简介
使用C++和Socket API实现的邮件收发客户端，支持SMTP发送和POP3接收。

## 功能特性
- [x] 项目框架搭建
- [ ] Socket通信封装
- [ ] SMTP邮件发送
- [ ] POP3邮件接收
- [ ] Base64编码/解码
- [ ] MIME邮件解析
- [ ] SSL/TLS加密支持
- [ ] 命令行交互界面
- [ ] GUI图形界面（计划中）

## 开发环境
- 编译器：GCC/MSVC/Clang
- 构建工具：CMake 3.10+
- 依赖库：OpenSSL（可选）

## 编译说明
```bash
mkdir build && cd build
cmake ..
make
```

## 使用说明
待完善...

## 项目结构
```
src/
├── core/      # 核心功能模块
├── cli/       # 命令行界面
└── gui/       # 图形界面（预留）
```

## 开发进度
查看 [开发日志](docs/CHANGELOG.md)

## 作者
mikey - SCNU
