# 补光灯 · Android TV

把电视盒子变成一块**纯白补光屏**：满屏 `#FFFFFF`、屏幕常亮、没有任何 UI，
给网课 / 直播 / 视频会议当补光灯用。

![电视上应用列表里的「补光灯」](docs/screenshot-apps.png)

> 打开就是这一屏白，遥控器不按就什么都不发生。

## 特性

- **纯白全屏**：`#FFFFFF`，沉浸式隐藏状态栏、导航栏，没有标题栏和任何按钮。
- **不会自己黑屏**：`FLAG_KEEP_SCREEN_ON`，同时把系统 `screen_off_timeout` 设成最大值。
- **遥控器可微调**：上下调亮度、左右调色温、OK 复位、返回退出（见下表）。
- **窗口级亮度兜底**：除了改颜色，还会把 `WindowManager` 的 `screenBrightness` 顶到 1.0，
  部分盒子的系统亮度是 40% 也能被这一屏覆盖掉。
- **小**：17 KB，零第三方依赖，`minSdk 21`（Android 5.0+）。

## 遥控器

| 按键 | 作用 |
| --- | --- |
| 上 / 下 | 亮度 100% → 30%，直接按比例压暗画面（不依赖盒子的系统调光） |
| 左 / 右 | 色温：纯白 → 自然白 → 暖白 → 冷白 |
| OK / 确定 | 复位为纯白 100% |
| 返回 | 退出 |

调亮度 / 色温时会弹一个 1 秒的小提示（`暖白 · 78%`），其余时间画面上什么都没有。

## 安装

要求 Android 5.0+，有遥控器即可。下载 [Release](../../releases) 里的 `whitelight.apk`：

```bash
adb connect <盒子IP>:5555
adb install -r whitelight.apk
adb shell am start -n com.andy.whitelight/.MainActivity
```

或者用仓库里的脚本（地址写在 `.tv` 里，或用 `TV=` 环境变量）：

```bash
echo 192.168.1.50:5555 > .tv
./install.sh     # 安装 + 设常亮 + 启动
./stop.sh        # 退出（等于遥控器按「返回」）
```

装完会出现在盒子的「应用」列表里，名字叫 **补光灯**，图标是个浅灰底的小太阳。
部分电视桌面不会自动放到首屏，需要进「应用 / 全部应用」里找。

## 自己构建

不用 Gradle，`aapt2 → javac → d8 → zipalign → apksigner` 一条命令：

```bash
export ANDROID_SDK="$HOME/android-sdk"      # 需要 platforms;android-34 + build-tools;34.0.0
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk
./build.sh
```

输出 `whitelight.apk`。首次构建会自动生成 `keystore.jks`（密码写在脚本里，仅供自用）；
**以后升级要保留这个文件**，否则签名变了只能先卸载再装。

依赖：JDK 17、Android SDK build-tools 34、`zip`、`keytool`。

## 「不够亮」不是 App 能解决的

跑了一圈之后确认，软件层面能做的只有「到纯白为止」：

- 满屏白已经是 RGB(255,255,255)，任何参数都不可能让它更亮，只能变暗。
- 盒子的 **显示和声音 → 高级显示设置**（BCSH：亮度 / 对比度 / 饱和度 / 色调）是给视频画面的
  后处理：亮度是黑电平、对比度是白电平增益，对纯白全都没效果，实测点「确定」确实写进了
  `persist.vendor.contrast.HDMI-A-0`，但画面不会变亮。
- 想从盒子直接调**显示器背光**（DDC/CI），在 RK3568 盒子上试过：EDID（`0x50`）能读，
  但驱动对 DDC/CI 地址 `0x37` 直接返回 `EOPNOTSUPP`，也就是固件层面禁用了。
  探测工具和结论见 [`tools/README.md`](tools/README.md)。

所以真正的亮度上限在显示器自己身上：进显示器菜单把 **亮度 / 对比度拉到 100**，
关掉 **Eco / 省电 / 自动亮度 / 动态对比度**。补光要近（1 米内、45° 侧上方），
屏前加一层硫酸纸/柔光布会柔和很多。

## 目录

```
app/
  AndroidManifest.xml
  res/values/           strings、主题（白色窗口背景）
  res/mipmap-*/         启动器图标
  res/drawable-*/       Android TV banner
  src/com/andy/whitelight/MainActivity.java
build.sh                aapt2 + javac + d8 + zipalign + apksigner
install.sh              安装 + 常亮 + 启动
stop.sh                 退出
tools/                  DDC/CI 探测工具（非 App 依赖）
```

## 已知限制

- 部分盒子的 `WindowManager.screenBrightness` 不生效，所以调亮度走的是「按比例压暗颜色」，
  好处是任何设备都有效，代价是极低档位会偏灰而不是变暗。
- 电视/显示器面板的背光是硬件控制的，App 再怎么写也调不上去。
- 只在 RK3568 / Android 13 的 GX8S 盒子上实测过，其他盒子没测。

## English

A 17 KB Android TV app that turns the screen into a pure-white fill light for video
calls and online teaching: full-screen `#FFFFFF`, keeps the screen awake, hides all
system UI. D-pad up/down dims, left/right changes color temperature, OK resets,
Back exits. Built without Gradle (`aapt2 → javac → d8 → zipalign → apksigner`).

## License

[MIT](LICENSE)
