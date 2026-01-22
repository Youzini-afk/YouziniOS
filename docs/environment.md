# YouziniOS 开发环境

## 配置日期
2026-01-22

## 主机系统
- 操作系统：Windows 11

## 开发工具

### QEMU
- 状态：已安装/已验证
- 版本：10.2.0
- 路径：`C:\Program Files\qemu\qemu-system-i386.exe`

### NASM
- 状态：已安装/已验证
- 版本：3.01
- 路径：`%LOCALAPPDATA%\bin\NASM\nasm.exe`

### 交叉编译器（i686-elf）
- 状态：已安装/已验证（阶段 2A 必需）
- 方案：预编译包（推荐）或 WSL
- 版本：-
- 路径：`tools\\cross\\bin\\`

### Make
- 状态：可选（当前使用批处理脚本替代）
- 版本：-

## 验证命令

在 PowerShell 中运行：

```
qemu-system-i386 --version
nasm --version
tools\cross\bin\i686-elf-gcc --version
tools\cross\bin\i686-elf-ld --version
```

## 安装建议（i686-elf 工具链）

- 下载：`i686-elf-tools-windows.zip`（GitHub Releases）
- 解压到：`D:\\YouziniOS\\tools\\cross\\`
- 确认存在：`tools\\cross\\bin\\i686-elf-gcc(.exe)`、`tools\\cross\\bin\\i686-elf-ld(.exe)`
