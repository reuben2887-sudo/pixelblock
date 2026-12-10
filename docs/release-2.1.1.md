# Pixelblock 2.1.1 · Android 触感反馈

本次只更新 Android APK，其他平台安装包保持 2.1.0。

## 触感反馈

- **轻触**：十字键、R/Z、菜单、音量键与游戏卡片。
- **明确点击**：A/B 按钮，与 iOS 的 light / medium 反馈层级对应。
- 只在首次按下和方向切换时触发，不随长按或自动连发连续振动。
- 无振动硬件的设备自动跳过，不影响游戏操作。
- 移除原生线程中的系统 UI 调用，避免首次触发触感反馈时出现 JNI 线程异常；布局继续按 `contentRect` 避让系统区域。

## 主流 Android 机型适配

- **Android 11 及以上**：优先使用 `PRIMITIVE_TICK` 与 `PRIMITIVE_CLICK`，并先检测设备是否支持对应原语。
- **Android 10**：回退到系统预定义的 `EFFECT_TICK` 与 `EFFECT_CLICK`。
- **Android 8 / 9**：使用 12ms / 24ms 短促单次波形；支持幅度控制的设备使用克制的强度。
- **Android 6 / 7**：使用极短振动回退，避免长时间嗡嗡振。
- Android 12 及以上通过 `VibratorManager` 获取默认振动器，旧系统使用兼容接口。

具体震感仍受马达、厂商 HAL、系统触感开关和强度设置影响，不能在所有机型上做到与 iPhone 完全相同的物理手感；本次统一的是触发事件、反馈层级和效果选择。

## 安装

`pixelblock-2.1.1.apk`，最低 Android 6.0，包含 arm64、armeabi-v7a、x86_64 三种库。

红米 K100 Pro Max 已完成基础操作实测；新增触感反馈仍欢迎红米、小米、华为、荣耀、三星、OPPO、vivo、一加等主流机型反馈具体手感与系统版本。

模拟器已验证安装、卡片、A/B、十字键、R/Z、菜单、音量键与长按操作，进程稳定，无 JNI 异常。

## SHA-256

```text
27432c9ee1e54fdf2a67536bfbd7d7d33933720b140ec961b025940e6944e00a  pixelblock-2.1.1.apk
```
