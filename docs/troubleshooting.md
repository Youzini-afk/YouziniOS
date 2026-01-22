# YouziniOS 问题记录（Troubleshooting）

> 记录安装/编译/运行过程中遇到的问题与解决办法，便于后续快速定位。

## 环境相关

### QEMU 未找到（命令不存在）
- 现象：`qemu-system-i386` 不是可识别的命令
- 处理：
  - 优先使用 winget 安装（如可用）：`winget install SoftwareFreedomConservancy.QEMU`
  - 或手动下载：https://qemu.weilnetz.de/w64/

### NASM 未找到（命令不存在）
- 现象：`nasm` 不是可识别的命令
- 处理：
  - 优先使用 winget 安装（如可用）：`winget install NASM.NASM`
  - 或手动下载：https://www.nasm.us/
  - 说明：winget 安装后可能需要“关闭并重开终端”才会生效；如果仍找不到，可检查 `C:\Users\<用户名>\AppData\Local\bin\NASM\nasm.exe`
## 编译相关

### boot.bin 不是 512 字节
- 现象：编译成功但大小不等于 512
- 处理：检查 `boot/boot.asm` 最后的 `times 510-($-$$) db 0` 与 `dw 0xaa55`

## 运行相关

### QEMU 黑屏/重启
- 建议：优先确认引导扇区是否包含 `0xAA55`，以及是否正确写入镜像/软盘参数

### Stage 4C 启动停在 BIOS / 无输出
- 现象：QEMU 窗口停在 `Booting from Floppy/Hard Disk...` 或黑屏；控制台只看到少量 debug 字符。
- 说明：Stage 4C 的 loader 目前在某些设备组合下可能遇到 BIOS INT13 读盘不稳定（卡住/不返回/几何参数异常）。
- 建议：
  - 先用 `stage4b` 验证图形/窗口/事件系统是否正常（排除非引导问题）。
  - `run.bat stage4c` 默认启用 debugcon（端口 `0xE9`）与 QEMU 日志：`build/qemu_stage4c.log`
  - 如需排障，记录控制台输出的 debug 字符串，配合日志一起查看。
