# DDC/CI 探测工具

一个不依赖任何库的 aarch64 静态小程序，用来在 Android 盒子上直接读写显示器的
DDC/CI（MCCS）参数——比如背光亮度、对比度。**和补光灯 App 无关**，只是排查亮度上限时用的。

## 结论（RK3568 / Android 13 GX8S）

| 操作 | 结果 |
| --- | --- |
| 读 EDID（地址 `0x50`） | ✅ 正常，256 字节 |
| 读写 DDC/CI（地址 `0x37`） | ❌ `EOPNOTSUPP` |
| 其它地址（`0x30/0x36/0x38/...`） | 正常返回（NAK 时是 `EIO`） |

DDC 总线（`/dev/i2c-8`，DesignWare HDMI）本身是通的，但驱动把 `0x37` 单独拒掉了，
也就是**固件层面禁用了 DDC/CI**，换显示器也没用，只能在显示器自己的菜单里调亮度。

## 用法

```bash
# 需要 root（adb root）
adb push tools/ddc /data/local/tmp/ddc
adb shell chmod 755 /data/local/tmp/ddc

adb shell /data/local/tmp/ddc func          # 查看总线支持的功能
adb shell /data/local/tmp/ddc info          # 读 brightness/contrast/...
adb shell /data/local/tmp/ddc get 0x10      # 读背光
adb shell /data/local/tmp/ddc set 0x10 100  # 背光拉满
adb shell /data/local/tmp/ddc read 0x50 16  # 读 EDID 前 16 字节
```

## 自己编译

源码 `ddc.c` 只用到了 `open/ioctl/read/write`，任何 aarch64 交叉编译器都行。用 zig 最省事：

```bash
zig cc -target aarch64-linux-musl -O2 -static -o ddc ddc.c
```

## 实现备注

- DDC/CI 请求：`6E 51 82 <VCP> 00 <XOR>`，回复 11 字节（`6E 88 02 ...`）。
- 写完要等 ~50–60 ms 再读回复，否则显示器还没准备好。
- 真实地址是 7 位的 `0x37`，数据里的 `0x6E/0x51` 是它左移一位后的源/目的地址。
