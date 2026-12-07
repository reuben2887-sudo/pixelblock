# Pixelblock 2.1.0

本次重点是赛车体验，包含 2.0 与 2.0.1 的全部内容。

## 赛车重做

- **第 9 位发车**：17 辆车同场，前方 8 辆、后方 8 辆，玩家从集团中间出发。
- **向上行驶**：起跑集团和后续车流统一向上移动，车辆从画面下方进入，道路继续向后滚动。
- **车流与名次**：NPC 速度不同并会变换车道，实时显示当前名次，超车增加分数。
- **NPC 防重叠**：合流前检查目标车道与旁车，行驶中保持最小跟车距离，连续变道也不会出现两车重合。
- **撞车动画**：双方旋转、滑出并产生碎片，约一秒后结束比赛。
- **难度平衡**：后方车辆起步速度略低，为玩家保留反应空间；不操作不会无故秒撞，主动连续变道才会增加风险。

## 同时包含

- 推箱子 108 关、打砖块 12 关及最终通关提示。
- 仅日语系统显示 7×7 点阵日文游戏界面，其他语言保持英文。
- App 名称简中、繁中、日文和英文本地化。
- Reuben 喜欢的 **macOS Big Sur 轻拟物风格**：电脑端游戏机图标，以及手机端图标与实际触控按钮。
- 空战我方金属红与金色、敌方暖灰白机身与中等饱和度座舱盖；空战菜单卡片同步新版配色。
- Linux 应用菜单图标路径修复；Windows 继续使用 EXE 内嵌图标。

## 安装包

| 平台 | 文件 |
|---|---|
| Linux Mint / Debian / Ubuntu | `pixelblock_2.1.0_amd64.deb` |
| Fedora / openSUSE | `pixelblock-2.1.0-1.x86_64.rpm` |
| Windows XP–11 | `Pixelblock.exe` |
| Android 6.0+ | `pixelblock-2.1.0.apk` |
| iPhone / iPad | `pixelblock-2.1.0-ios.ipa` |

iPA 未签名，需要 AltStore、Sideloadly、全能签或自有开发者证书自签。

真实 Windows XP、iPhone/iPad 2.1.0 真机以及华为、三星折叠屏仍需实测，欢迎通过 Issue 反馈。

## SHA-256

```text
2d842c271390bbecd1ee0455e470320d93aa6249af1e768a2040c76d9c520649  Pixelblock.exe
bf4d95b0ab4565eb21a83ca40b60ae82f6f43245bcc368edfc0542ce73bf8c02  pixelblock-2.1.0-1.x86_64.rpm
7ab1d1cc076a82f49266fe3ca7e86d4b68b2e3179947116639e6075476fdb00d  pixelblock-2.1.0-ios.ipa
1624dca2b5e4542e8c3c90da756cd60cab7bfa9d9a54678b161bf623e38dc57c  pixelblock-2.1.0.apk
277f74cb21d708d86fa8f1e834211a14924cfa0ac99c7bfab101fcd17db61ad1  pixelblock_2.1.0_amd64.deb
```
