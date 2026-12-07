# Pixelblock 2.0.0

六个像素小游戏：方块、打砖、贪吃蛇、赛车、推箱、空战。所有游戏都在同一个应用窗口内运行。

## 本次更新

### 游戏内容

- 推箱子内置 Game Boy 经典 **108 关**，显示当前关数，最终有关卡全部完成提示。
- 打砖块扩展为 **12 关**，全部完成后显示明确的通关画面。
- 空战重新配色：我方为金属红机身、金色座舱盖；敌方为暖灰白机身，五种座舱盖采用中等饱和度。

### 日语与本地化

- 系统语言为日语时，游戏内菜单、分数、关卡、操作说明、暂停、重开和通关提示切换为 **7×7 点阵片假名**。
- 只有日语系统会切换游戏界面；中文、英文及其他语言仍显示英文游戏界面。
- App 名称按系统语言显示：简中「像素方块厅」、繁中「像素方塊廳」、日文「ピクセルブロック」，其他语言为 Pixelblock。

### 图标与手机控件

本版的图标与触控按钮采用 **Reuben 个人喜欢的 macOS Big Sur 轻拟物风格**：柔和渐变、细描边和轻微投影，同时保留游戏本身的 8bit 像素画面。

- 电脑端采用 Big Sur 风格游戏机图标，保留独立机身外框和透明背景，四角统一为圆润弧形。
- 手机端采用同风格图标与实际触控按钮，十字键、A/B、R/Z 与底部胶囊键统一材质，布局与触控逻辑不变。
- iOS 图标使用 **1024×1024 满版正方形原图**，不预先裁切圆角，由系统统一套用遮罩。
- Android 同时提供普通图标和自适应图标，主要内容保留在自适应安全区域。

### 平台适配

- Linux、Windows、Android、iOS 共用同一套游戏逻辑。
- iPhone Duo、iPad、华为与三星主流折叠屏已有布局规则；折叠屏适配仍需真机验证，欢迎反馈。

## 安装包

| 平台 | 文件 |
|---|---|
| Linux Mint / Debian / Ubuntu | `pixelblock_2.0.0_amd64.deb` |
| Fedora / openSUSE | `pixelblock-2.0.0-1.x86_64.rpm` |
| Windows XP–11 | `Pixelblock.exe` |
| Android 6.0+ | `pixelblock-2.0.0.apk` |
| iPhone / iPad | `pixelblock-2.0.0-ios.ipa` |

iPA 未签名，需要 AltStore、Sideloadly、全能签或自有开发者证书自签。免费 Apple ID 自签通常有效期为 7 天，具体以工具和 Apple 的规则为准。

## 验证说明

- 2.0 在 Linux Mint 本机完成构建与运行检查。
- Windows 版本为 32 位静态构建，保留 XP 子系统标记；真实 Windows XP 仍需实测。
- Android 完成三种 ABI 构建、APK 签名检查，以及模拟器安装、启动、菜单进入空战和实际游玩验证；折叠屏与真机体验仍需实测。
- 旧版 iPA 曾在 iPhone 15 Pro / iOS 27 上实测无问题；2.0 的图标、控件与日文界面请安装后复测。
- 欢迎通过 Issue 提交崩溃、操作、排版和设备适配问题，并附系统版本、设备型号与复现步骤。

## SHA-256

```text
4a93992160a92bd56b0b1f3a1b014a1f01278ccf4cda73686336662b303cc1f5  Pixelblock.exe
f4b677360a9c15a79324bc6d92931aeaf6c9c80e451e8f8a8624559fc87777da  pixelblock-2.0.0-1.x86_64.rpm
90e6bee32b839531c30061d0ce2b25b6fc94fd57843f7cbc16ef477cda374f56  pixelblock-2.0.0-ios.ipa
d0a628275ca7cdf78e665e619bea042af7b679273516db9927540d5faafe2169  pixelblock-2.0.0.apk
fd415ed03dd07df1cb3bd814043f030215c8ab9ae657fa608e7d393fd3a2da18  pixelblock_2.0.0_amd64.deb
```
