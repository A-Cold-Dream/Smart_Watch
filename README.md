# Smart Watch · STM32F411 触屏智能手表

这款智能手表以 **STM32F411CEU6** 为主控，采用 FreeRTOS 调度五个传感器采集任务，在 240 × 280 触屏上运行 LVGL 界面。除了查看时间与环境数据，还可以设置熄屏后仍能唤醒手表的倒计时，通过蓝牙更新固件。

[快速开始](#快速开始) · [蓝牙升级](#蓝牙升级) · [固件设计](#固件设计) · [硬件原理图](智能手表原理图.pdf) · [Bootloader 与升级工具](Smart_Watch_BootLoader.zip)

<p align="center">
  <img src="docs/watchui/home.png" width="23%" alt="主表盘，显示日期、时间、步数和温湿度">
  <img src="docs/watchui/control.png" width="23%" alt="下拉控制中心，蓝牙已开启">
  <img src="docs/watchui/apps.png" width="23%" alt="双列应用菜单">
  <img src="docs/watchui/timer.png" width="23%" alt="倒计时设置为 5 分 30 秒">
</p>

<details>
<summary>查看更多界面 · 温湿度、气压、日期设置、秒表</summary>

<p align="center">
  <img src="docs/watchui/climate.png" width="23%" alt="温湿度页面的负温度和相对湿度测试值">
  <img src="docs/watchui/pressure.png" width="23%" alt="以 hPa 显示的气压">
  <img src="docs/watchui/date.png" width="23%" alt="月份、日期、星期滚轮和年份调节">
  <img src="docs/watchui/stopwatch.png" width="23%" alt="秒表的开始与结束按钮">
</p>
</details>

以上为 WatchUI 在 LVGL 主机模拟环境中的截图，使用测试数据并隐藏了 FPS。当前固件的[表盘电量与步数](Middlewares/WatchUI/screens/ui_home.c)为演示值。光学页显示 EM7028 原始采样值，尚未计算心率或血氧。

## 操作与功能

| 从表盘出发 | 可以做什么 |
| --- | --- |
| 向右滑 | 打开应用菜单，上下滚动浏览。选择 `Settings` 可设置时分秒、年月日和星期，日期滚轮按月份和闰年调整天数。 |
| 向下滑 | 打开控制中心，调节背光、开关蓝牙或关机。这里的蓝牙按钮与 `Bluetooth` 页的开关同步。 |
| 向左滑 | 查看设备信息。设备页和控制中心各保留 3 个带 `+` 的扩展按钮，暂未绑定功能。 |
| 静置 15 秒 | 背光熄灭，MCU 进入 STOP 模式。按 KEY1 唤醒，运行中的倒计时也能唤醒手表。 |

**试一次熄屏倒计时。** 在 `Timer` 中设定 30 秒，点击 `Start`，返回表盘后不再操作。屏幕应在约 15 秒后熄灭，倒计时结束时自动亮屏并显示 `Time's up!`。倒计时最长为 59 分 59 秒。秒表支持暂停、继续和结束，休眠前会暂停，退出秒表页会清零。

### 传感器读数

| 菜单 | 器件 | 任务周期 | 页面数据 |
| --- | --- | ---: | --- |
| Climate | AHT21 | 1 s | 温度（°C）、相对湿度（%），详情页保留一位小数 |
| Motion | MPU6050 | 20 ms | 三轴加速度和三轴角速度原始值 |
| Magnetic | LSM303DLHC | 20 ms | 三轴磁场原始值、三轴加速度（mg） |
| Pressure | SPL06-001 | 50 ms | 补偿后的气压（hPa） |
| Optical | EM7028 | 10 ms | 光学原始值 |

表中列的是 [FreeRTOS 任务](Core/Src/freertos.c)的调度周期。传感器输出速率和界面刷新周期各自独立。表盘时间、温湿度每秒检查一次，其他传感器详情页每 200 ms 读取最新样本，数值变化时才更新文本。

## 快速开始

仓库根目录是 APP 工程。初次烧录空白芯片时，需要同时安装配套 Bootloader。工程已包含 STM32 HAL、FreeRTOS 10.3.1 和 LVGL 9.4.0，可用 STM32CubeMX 打开 [Smart_Watch.ioc](Smart_Watch.ioc) 查看外设配置。

### 1. 编译 APP

将 CMake 3.22 或更高版本、Ninja、Arm GNU Toolchain（含 `arm-none-eabi-gcc` 和 `arm-none-eabi-g++`）以及 Python 3 加入 PATH。

```sh
git clone https://github.com/A-Cold-Dream/Smart_Watch.git
cd Smart_Watch
cmake --preset Release
cmake --build --preset Release
```

需要调试时，将两条命令中的 `Release` 都换成 `Debug`。[打包脚本](cmake/package_app.py)在链接后自动生成以下文件。

| `build/Release/` 下的文件 | 使用场景 |
| --- | --- |
| `Smart_Watch.elf` | ST-Link 下载和调试。包含 APP 加载地址、固件长度和 CRC32 等启动校验信息。 |
| `Smart_Watch.bin` | 蓝牙升级时发送给 Bootloader 的 APP 镜像。由 Bootloader 校验后写入就绪记录。 |

### 2. 首次烧录

将 [Smart_Watch_BootLoader.zip](Smart_Watch_BootLoader.zip) 解压到仓库的上一级目录，让 `Smart_Watch_BootLoader` 与 `Smart_Watch` 并列。压缩包中带有旧的构建缓存，以下命令使用新的输出目录。

```sh
cd ../Smart_Watch_BootLoader
cmake --preset Release -B out/Release
cmake --build out/Release
```

1. 用 ST-Link 连接开发板，在 STM32CubeProgrammer 中将 `out/Release/Smart_Watch_BootLoader.bin` 写入 **`0x08000000`**。
2. 选择 `../Smart_Watch/build/Release/Smart_Watch.elf` 下载 APP。按扇区擦除，保留存放 Bootloader 的扇区 0 和 1。
3. 复位，待 Bootloader 校验通过后短按并松开 KEY1，进入表盘。

> **如果复位后总是进入升级等待界面**，先检查是否只把 APP 的 `.bin` 写到了 `0x08008000`。这种方式会缺少末尾的 16 字节就绪记录。可重新下载 APP 的 `.elf`，或通过蓝牙发送完整的 `.bin`。

## 蓝牙升级

APP 和 Bootloader 共用串口透传蓝牙模块。APP 打开蓝牙后，每 500 ms 通过 USART1 发送测试字符 `A`。**升级由 Bootloader 接收**，需要先复位，在启动界面长按 KEY1 约 0.8 秒。APP 缺失或校验失败时会自动进入升级模式。

电脑需要 BLE 适配器，蓝牙模块需工作在双向串口透传模式。在 **`Smart_Watch_BootLoader` 工程根目录** 下执行以下命令，将“设备地址”换成扫描结果。

```sh
python -m pip install bleak
python tools/ota_ble.py scan
python tools/ota_ble.py send "设备地址" "../Smart_Watch/build/Release/Smart_Watch.bin"
```

- 出现多个可用特征时，运行 `python tools/ota_ble.py inspect "设备地址"`，在发送命令末尾追加 `--write "写入特征UUID" --notify "通知特征UUID"`。
- 显示 `Update complete` 后，短按 KEY1 启动新固件。
- 本项目采用**单 APP 分区**。擦写过程中断电后没有备用 APP 可回滚，重新上电进入升级模式后需重发完整镜像。

| Flash 区域 | 起止地址（含首尾） | 容量 |
| --- | --- | ---: |
| Bootloader | `0x08000000` – `0x08007FFF` | 32 KiB |
| APP 镜像 | `0x08008000` – `0x0807FFEF` | 491,504 B |
| APP 就绪记录 | `0x0807FFF0` – `0x0807FFFF` | 16 B |

分区见[链接脚本](STM32F411XX_FLASH.ld)。[CMake 配置](CMakeLists.txt)将 APP 中断向量表偏移设为 `0x8000`，与 APP 起始地址一致。

## 固件设计

### 从传感器到屏幕

以温湿度为例，[AHT21 任务](Core/Src/freertos.c)每秒调用一次 [AHT21_Read()](Components/Sensors/Src/AHT21.c)。各传感器通过 [sensor_i2c.c](Components/Sensors/Src/sensor_i2c.c) 访问共享软件 I²C 总线，由 `ReadDataMutex` 保护一次总线事务。

[显示服务](APP/Src/Services/watch_display.c)由 LVGL 任务调用，在临界区内复制最新样本，退出临界区后再格式化数据并更新 LVGL 控件。同一份数据在表盘显示整数，在温湿度详情页显示一位小数。传感器任务无需持有页面控件指针。

### 蓝牙开关与发送队列

下拉菜单和蓝牙页共用 [BT_SetEnabled()](APP/Src/Tasks/Uart_APP.c)。任一开关改变模块供电后，二值信号量 `BT_switch` 通知显示任务重新读取使能引脚 PA8，同步两个控件的状态。[蓝牙任务](Core/Src/freertos.c)将测试数据放入 `BTTxQueue`，由独立的串口任务取出并发送。

### 熄屏后的计时

亮屏期间，[倒计时](APP/Src/Tasks/WatchTimer.c)使用 FreeRTOS 单次软件定时器。准备进入 STOP 时，[电源管理](APP/Src/Services/watch_power.c)根据剩余时间设置 RTC Alarm A，暂停传感器采集并关闭蓝牙、触摸和显示。若 KEY1 提前唤醒，固件会扣除休眠时长并恢复倒计时。若闹钟到期，显示任务会切到提醒页。

### 显示与内存

ST7789 屏幕分辨率为 240 × 280，触摸控制器为 CST816。一帧 RGB565 图像需要 134,400 字节，超过芯片的 128 KiB SRAM。这里采用 **两块 20 行缓冲区**，合计只需 `240 × 20 × 2 × 2 = 19,200` 字节。

[屏幕驱动](Components/Display/Src/lcd_init.c)在初始化和唤醒时将 SPI1 设为 25 MHz。[刷屏回调](APP/Src/Services/watch_display.c)交换 RGB565 的高低字节后，通过 [8 位 DMA](Components/Display/Src/lcd.c) 发送像素。传输一块时，LVGL 可以在另一块上继续绘制。

| Release 构建 | LVGL 内存池 | RAM 占用 | APP Flash 占用 |
| --- | ---: | ---: | ---: |
| WatchUI（默认） | 36 KiB | 93,464 B（71.31%） | 224,748 B（45.73%） |
| GUI Guider 旧界面 | 48 KiB | 105,704 B（80.65%） | 277,816 B（56.52%） |

[WatchUI](Middlewares/WatchUI/ui.c) 保留主表盘，按需创建其他页面，离开时释放不再使用的控件。与旧版相比，默认构建节省 **12,240 B RAM** 和 **53,068 B Flash**。

以上数据来自 Arm GNU 14.3.1、`-Os` 的链接报告。RAM 一栏包含已预留的内存池，运行时堆使用量会随页面变化。Flash 百分比按 APP 镜像分区计算。

### 修改和扩展

| 目标 | 代码入口 |
| --- | --- |
| 修改表盘、菜单和配色 | [WatchUI 页面](Middlewares/WatchUI/screens) · [主题](Middlewares/WatchUI/ui_theme.h) · [页面创建与释放](Middlewares/WatchUI/ui.c) |
| 为 `+` 按钮添加功能 | 在[控制中心](Middlewares/WatchUI/screens/ui_control.c)或[设备页](Middlewares/WatchUI/screens/ui_left.c)找到 `UI_Shortcut`，将 `LV_SYMBOL_PLUS` 换成目标图标，将 `NULL` 换成点击回调。 |
| 关闭左上角帧率显示 | 将 [watch_display.h](APP/Inc/watch_display.h) 中的 `WATCH_SHOW_FPS` 设为 `0` 并重新编译。 |
| 调整熄屏时间或查看 RTC 唤醒 | [watch_display.c](APP/Src/Services/watch_display.c) 中的 `SCREEN_IDLE_TIMEOUT_MS` · [电源管理](APP/Src/Services/watch_power.c) · [计时逻辑](APP/Src/Tasks/WatchTimer.c) |
| 查看蓝牙双开关同步与串口队列 | [控件绑定](Middlewares/MyUI/custom/custom.c) · [蓝牙开关与入队](APP/Src/Tasks/Uart_APP.c) · [发送任务](Core/Src/freertos.c) |

[旧版 GUI Guider 界面](Middlewares/MyUI)仍保留在仓库中。在 APP 根目录执行以下命令即可单独编译旧版，默认 Release 目录的配置保持不变。

```sh
cmake --preset Release -B build/legacy -DWATCH_USE_NEW_UI=OFF
cmake --build build/legacy
```

## 许可证

项目采用 [MIT 许可证](LICENSE)。第三方组件和 GUI Guider 生成文件的授权条款见各自目录或文件头。
