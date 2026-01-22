# YouziniOS

个人从零构建的 x86（i686）实验操作系统：从引导扇区、保护模式、IDT/IRQ、键鼠驱动，到 VBE 图形、窗口管理器与 UI 控件。

> 主要开发环境：Windows 11 + QEMU + NASM + i686-elf 交叉工具链  
> 进度记录：`docs/progress.md`  
> 环境说明：`docs/environment.md`  
> 常见问题：`docs/troubleshooting.md`

## 功能概览（按阶段）

- Stage 1：boot sector + 文本输出
- Stage 2：加载内核、进入 32-bit 保护模式、C 内核运行
- Stage 2B：IDT/ISR/PIC + 键盘输入
- Stage 2C：命令行 Shell（help/clear/version/echo/reboot）
- Stage 3A：VBE 图形模式 + 基础绘图
- Stage 3B：图形模式字体渲染 + 颜色/滚屏
- Stage 3C：PS/2 鼠标 + 光标
- Stage 4A：窗口管理器（标题栏/边框/关闭按钮/拖拽/置顶）
- Stage 4B：事件系统（队列/分发/焦点/输入事件化）
- Stage 4C：UI 控件（按钮/标签/文本框/复选框）— 当前暂停排查启动稳定性

## 依赖与安装

详细见 `docs/environment.md`，最小集合：

- QEMU（建议 `qemu-system-i386.exe`）
- NASM
- i686-elf 交叉工具链：`i686-elf-gcc` / `i686-elf-ld`（建议解压到 `tools/cross/bin/`）

## 构建与运行

在项目根目录：

- 构建：`build.bat <stage>`
- 运行：`run.bat <stage>`

可用 stage：

- `stage1`
- `stage2`
- `stage3a` / `stage3b` / `stage3c`
- `stage4a` / `stage4b` / `stage4c`

## 调试（启动/引导）

Stage 4C 默认启用了 QEMU `debugcon`（端口 `0xE9`）和日志，方便定位 boot/loader 的执行位置：

- `run.bat stage4c` 会在控制台打印类似 `B...A...` 的标记
- QEMU 日志输出到 `build/qemu_stage4c.log`

如果你在折腾引导加载/磁盘读盘问题，优先看 `docs/troubleshooting.md`。

## 目录结构

- `boot/`：boot sector + 二阶段 loader（BIOS 实模式、读盘、切保护模式、VBE）
- `kernel/`：内核入口、IDT/ISR/PIC 等
- `drivers/`：键盘/鼠标/定时器等
- `gui/`：图形系统、窗口管理器、事件系统、控件
- `apps/`：示例应用（如 shell）
- `lib/`：基础库（string 等）
- `docs/`：环境、进度、排障、审查记录
- `build/`：编译产物（默认不进 git）

