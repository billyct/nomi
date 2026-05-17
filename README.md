# Nomi

Cardputer / Cardputer ADV 上的电子宠物小猫（v1：经典养成 + 程序化画面 + 音效）。

## 第一次烧录

### A. 硬件

1. 使用 **能传数据的 USB-C 线**。
2. 侧方电源开关拨到 **ON**（日常使用）。
3. **下载模式**（每次上传固件前）：
   - 开关拨到 **OFF**
   - **按住** 设备旁的 **G0**
   - 插入 USB
   - **松开** G0  
   macOS 上串口多为 `/dev/cu.usbmodem*`。

### B. 开发环境

1. 安装 [PlatformIO](https://platformio.org/)（或 VS Code / Cursor 的 PlatformIO IDE 扩展）。
2. 打开本仓库目录。
3. 终端编译上传（若 `pio` 不在 PATH，用 `python3 -m platformio`）：

```bash
cd /Users/billyct/Projects/nomi
python3 -m platformio run -e m5stack-cardputer -t upload
python3 -m platformio device monitor
```

### C. 上传后

开关拨 **ON**，重新上电或按 RST。

## 按键

| 键 | 动作 |
|----|------|
| **F** | 喂食 |
| **P** | 抚摸 |
| **G** | 玩耍 |
| **S** | 睡觉 / 醒来 |
| **C** | 清洁 |

- 睡觉时只有 **S** 可唤醒，其它键无效。
- 长期不照顾会 **生病**（不会死亡），照顾并休息可恢复。
- **v1 不存档**：关机后状态重置。

## 项目结构

```
nomi/
├── platformio.ini
├── src/
│   ├── config.h
│   ├── main.cpp
│   ├── pet.*
│   ├── simulation.*
│   ├── renderer.*
│   ├── input.*
│   └── audio.*
└── docs/superpowers/   # 设计与实现计划
```

## 常见问题

| 现象 | 处理 |
|------|------|
| 找不到串口 | 下载模式（OFF + G0 + 插线）；换线/口 |
| 上传失败 | 再进下载模式；关闭串口监视器 |
| 屏幕全黑 | 开关 ON；重新上电 |
| 按键无反应 | 确认固件已烧录；键盘需 `M5Cardputer.update()` |
| 无声音 | 固件会调用 `Speaker.begin()`；确认未插 3.5mm 耳机（会切到耳机孔）；调高系统音量 |
| 屏幕闪 | 已用离屏缓冲；若仍闪可反馈固件版本 |

## 路线图

- v1 — 当前：四属性、生病、睡觉、音效、程序化猫
- v0.2 — NVS 存档与离线结算
- v0.3 — 像素精灵
- v0.4 — 成长阶段与随机事件

## 参考

- [Cardputer ADV](https://docs.m5stack.com/en/core/Cardputer-Adv)
- [M5Cardputer 库](https://github.com/m5stack/M5Cardputer)
