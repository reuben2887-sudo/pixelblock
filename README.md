# Pixelblock · 像素方块厅

六个像素小游戏装进一个窗口：**方块、打砖、贪吃蛇、赛车、推箱、空战**。
推箱子内置 Game Boy 经典 **108 关**，打砖块 **12 关**，通关后有明确的全部通关提示。
同一套核心代码，构建出 Linux、Windows、Android、iOS 四个平台的版本。

## 2.1.1 Android 触感反馈

- 十字键、R/Z、菜单与音量键使用轻触反馈，A/B 使用更明确的点击反馈，菜单卡片也有轻触反馈。
- Android 11 及以上优先使用 `PRIMITIVE_TICK / PRIMITIVE_CLICK`，Android 10 使用预定义效果，Android 8/9 使用短促波形，Android 6/7 使用极短振动回退。
- 只在首次按下和方向切换时触发，不随长按或自动连发连续振动；无振动硬件的设备自动跳过。
- 触感层级与 iOS 保持一致，具体强弱会受各品牌马达和系统触感设置影响。

## 2.1.0 赛车更新

- **第 9 位发车**：前方 8 辆、后方 8 辆，玩家从 17 车集团的中间出发，不再从队尾或首位起步。
- **向上行驶**：起跑集团和后续车流统一向上移动，车辆从画面下方进入，道路向后滚动。
- **真实车流**：车辆速度不同并会变换车道，实时显示当前名次，超车增加分数。
- **NPC 防重叠**：合流前检查目标车道，跟车保持距离，连续变道也不会两车重合。
- **撞车表现**：双方旋转、滑出并产生碎片，约一秒后结束比赛。
- 同时包含 2.0.1 的 Linux 应用菜单图标修复与全平台空战卡片配色更新。

## 2.0 更新内容

- **推箱子**：内置 Game Boy 经典 108 关，逐关显示进度，最终有关卡全部完成提示。
- **打砖块**：扩展为 12 关，全部完成后显示通关画面，不再只提示重复挑战原有关卡。
- **日语游戏界面**：仅当系统语言为日语时，菜单、HUD、操作说明、暂停和通关提示切换为 7×7 点阵片假名；其他语言保持英文，不跟随中文系统变化。
- **App 名称本地化**：简中「像素方块厅」、繁中「像素方塊廳」、日文「ピクセルブロック」，其他语言显示 Pixelblock。
- **电脑端 Big Sur 风格游戏机图标**：Reuben 喜欢 macOS Big Sur 的轻拟物图标风格，因此保留独立游戏机外框与透明背景，四个角统一为圆润弧形，并加入轻渐变、细描边与柔和阴影。
- **手机端 Big Sur 风格图标与实际触控按钮**：同样采用 Reuben 喜爱的 Big Sur 轻拟物风格，十字键和 A/B 使用统一材质；iOS 使用苹果要求的 1024×1024 满版正方形原图，由系统套用圆角；Android 提供普通与自适应图标。
- **空战配色**：我方使用金属红机身与金色座舱盖；敌方使用暖灰白机身，五种座舱盖调整为中等饱和度，保留颜色区分。
- **窗口整合**：六个游戏均在同一个应用窗口内切换，不再启动独立游戏窗口。

这六个游戏，是我小时候在 Game Boy 和功能机上玩得最多的六款。那时候没有网络、没有攻略、没有 3A 大作，一个方块、一条蛇、几块砖，就能让人抱着机器坐一下午。现在把它们装进一个小窗口里，操作还是那几个键，规则还是那几条，但那种简单的快乐，真的回来了。

![菜单](docs/screenshot.png)

## 下载

安装包见 **Releases**。

| 平台 | 文件 | 验证状态 |
|---|---|---|
| Linux Mint（deb） | `pixelblock_2.1.0_amd64.deb` | **已实测** |
| Fedora / openSUSE（rpm） | `pixelblock-2.1.0-1.x86_64.rpm` | 构建通过，未实测 |
| Windows（XP–11） | `Pixelblock.exe` | Wine 下验证，未在真实 XP 机器实测 |
| Android（APK） | `pixelblock-2.1.1.apk` | 红米 K100 Pro Max 已实测基础操作，新增触感反馈待更多真机验证 |
| iPhone / iPad（iPA） | `pixelblock-2.1.0-ios.ipa` | 2.1.0 完成构建与包内检查；旧版已在 iPhone 15 Pro / iOS 27 实测，需要自签 |

## 安装

### Linux Mint / Debian / Ubuntu

```bash
sudo apt install ./pixelblock_2.1.0_amd64.deb
```

### Fedora / openSUSE

```bash
sudo dnf install ./pixelblock-2.1.0-1.x86_64.rpm
```

### Windows

解压后双击 `Pixelblock.exe`，无需安装、无额外 DLL。首次运行若出现 SmartScreen 提示，选择「更多信息 → 仍要运行」。

### Android

允许安装未知来源应用后直接安装，或 `adb install pixelblock-2.1.1.apk`。最低 Android 6.0，包含 arm64、armeabi-v7a、x86_64 三种库。

### iOS

iPA **未签名**，需要自签工具：AltStore、Sideloadly、或你自己的开发者证书。
Bundle ID 为 `com.reuben.pixelblock`，可与自用版（`com.reuben.pixelboy`）共存。
使用免费 Apple ID 自签有效期 7 天，到期重签即可。

如果只是偶尔安装，AltStore / Sideloadly 就够用；需要长期、频繁自签时，可以考虑 **全能签**。它采用付费授权，实际使用中比爱思更省心。授权价格、有效期和功能以官方说明为准，请通过官方渠道了解后再决定是否购买。不同工具在 iOS 各版本上的兼容性与稳定性可能不同，本项目与这些工具均无关联。

## 玩法

| 操作 | 作用 |
|---|---|
| 方向键 / WASD | 移动、选择 |
| 回车 / 空格 | 确认、开始 |
| P | 暂停 |
| R | 重开 |
| M | 静音 |
| Esc | 返回菜单 |

手机端使用屏幕上的十字键 + A/B 按钮：A 确认，B 暂停，另有 MENU / SOUND 胶囊键。

## 屏幕适配

- **iPhone Duo、华为 / 三星主流折叠屏**：布局按系统 `contentRect` 与 dp 上限处理，控制区尺寸封顶、避开任务栏。**目前属于理论适配，未在真机上验证**，欢迎折叠屏用户反馈。
- **iPad**：支持四个方向，棋盘按可用高度缩放，控制带保留最小高度。
- 桌面端固定 720×700 逻辑分辨率，最近邻放大。

![手机端 2.0](docs/android-phone-2.0.png)
![折叠屏](docs/android-foldable.png)

## 关于这个项目

本项目由 **Reuben** 设计并逐项验收，代码与调试由 **Kimi 3.1 Pro** 与 **DeepSeek V4.1 Flash** 联合完成。

- 每个图标的细节（配色、描边、留白、对齐、像素偏移）反复调整 **超过 30 次**，均由 Reuben 亲自确认。
- iOS 贪吃蛇的触控问题曾反复出现，Reuben 花了**整整一天**与两个 AI 一起复现、定位并最终修复。
- 单窗口合集架构、各平台打包、折叠屏与 iPad 布局规则由 Reuben 提出并逐版验收。

AI 负责实现，Reuben 负责设计、审美与最终是否可用。

## 打赏

如果你觉得这个项目对你有帮助，欢迎微信扫码打赏一杯咖啡，非强制。

![微信赞赏码](docs/donate.jpg)

## 反馈

欢迎提交 **Issue**（bug、崩溃、设备适配问题）和 **Pull Request**。

目前明确待验证：真实 Windows XP 机器、Android 真机、iPhone Duo 与折叠屏真机。

## 构建

```text
desktop/   Linux（X11），make；打包见 packaging/build-deb.sh 与 build-rpm.sh
windows/   MinGW i686 交叉编译，make，产物 Pixelblock.exe
android/   原生 Activity，build.sh 直接出 APK（需要 NDK + build-tools + android.jar）
ios/       Makefile 交叉编译出未签名 iPA（需要 iOS SDK、clang、lld）
```

## 许可

代码以 **MIT** 协议发布，见 `LICENSE`。像素素材由本项目绘制。
本项目为非官方作品，与任何游戏或硬件厂商无关。
