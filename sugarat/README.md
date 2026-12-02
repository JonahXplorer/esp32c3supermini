# Sugarat Button 舵机遥控与 Jarvis 对话

独立 ESP32-S3 固件。360×360 主屏使用 Sugarat Reactor 主控原图。收音时核心常亮，内圈随音量微微变化，播放回复时再亮一层，通话结束时慢慢熄灭。说 **Jarvis** 开始通话。点击顶部或下拉打开控制中心，可以结束通话、从 `Manual control` 进入舵机页，或从 `Network` 进入配网。点 `Position A` 或 `Position B` 切换目标，拖动 `B angle` 或 `Travel time / 90°` 滑块调节角度或速度。达到目标设定后松手，界面会等接收端确认。B 点以 5° 为步长，位于 B 点时立即移动，位于 A 点时下次切到 B 点生效。速度显示为 90° 行程的估计用时，向右滑更快。ESP32-C3 的 GPIO4 实体按键使用同一组设定，屏幕会同步接收板回报的状态。

| 项目 | 设置 |
| --- | --- |
| Sugarat Button | ESP32-S3，COM18，360 × 360 ST77916 圆屏，CST816 触摸 |
| 舵机接收板 | ESP32-C3 Super Mini，COM21 |
| GPIO6 | A 为 1000 µs，90° 对应 2000 µs，约 145° 对应 2500 µs |
| GPIO7 | A 为 2000 µs，90° 对应 1000 µs，约 145° 对应 500 µs |
| 角度 | 两路同步调节，0–145°，每次接收端上电默认 90° |
| 速度 | 两路共用，90° 行程约 0.20–1.00 秒，每次接收端上电默认约 0.40 秒 |
| 无线连接 | ESP-NOW 按已有 Wi-Fi MAC 配对，C3 自动跟随 Sugarat 的 2.4 GHz 信道 |

角度由各路校准点之间的脉宽插值估算。实际角度和转动时间取决于舵机和负载。`B angle` 显示接收端已开放的角度范围。实测流程见 [ESP32-C3 接收端说明](../esp32c3/README.md#校准遥控上限)。

## 实体电源键

- **开机**：关机时长按 Sugarat 的实体电源键 1 秒。固件确认按住后才启动屏幕、网络和语音。冷启动时芯片初始化也会占用少量时间。
- **关机**：开机后重新按住实体电源键至少 1.2 秒，再松手。设备保存设置、结束语音并熄屏。电池供电时切断主电源，接 USB 时进入深度睡眠。

## Jarvis 语音

- 首次启动时连接 `Sugarat-Jarvis-XXXX` 热点，通过 Agent Link 配网页设置 2.4 GHz Wi-Fi。Sugarat 按当前 Wi-Fi 信道发送 ESP-NOW。C3 失联后轮询本机地区配置允许的信道，收到已配对 Sugarat 的数据后锁定该信道。舵机页显示 `Finding receiver...` 或已连上的信道。配网热点仍使用信道 6。
- 在 `Settings → Network → Voice server` 选择 `Overseas` 或 `China`，确认后设备会重启。未保存环境选择时默认使用海外。两边独立保存设备绑定，共用 Wi-Fi 设置。
- 国内和海外均使用 `product_id=37`（`PulseSyncCluster`）申请激活码。从旧产品升级时，板子会用原设备 SN 重新申请激活码。若出现 `deviceAlreadyBound`，请在当前平台核对旧设备记录的产品 ID，处理旧绑定后再认领。
- 首页显示六位激活码时，在屏幕提示的平台认领设备并绑定支持语音的 Agent。完成绑定后可用 **Jarvis** 唤醒。[海外平台](https://bot.sugarat.ai) · [国内平台](https://bot.deotaland.cn)
- 说 **Jarvis** 后接着说话。设备通过 ESP-SR 的单麦 AFE 在本地做语音活动和 WakeNet 检测，唤醒后缓冲最多约 8 秒语音，Agent Link 的 Realtime 会话就绪后才发送。通话使用已绑定 Agent 的最近一个会话，没有会话时会尝试创建。
- 通话时可以说「打开面罩」或 `Open the visor` 去 B 点，说「关闭面罩」或 `Close the faceplate` 回 A 点。设备收到语音服务的最终转写后，直接匹配开合口令并通过 ESP-NOW 发给舵机板。舵机状态由 C3 回报。
- Realtime 回复从 Sugarat 扬声器播放。播放期间上传静音，播放结束后恢复真实麦克风。下拉并点击 `End call`，设备回到首页并恢复唤醒待机。
- 控制中心的四宫格提供设置、舵机、网络和挂断。待机时挂断置灰，向上滑可关闭控制中心。
- 主屏接入现有 16 个设备状态。屏幕使用两块 360×360 的 PSRAM 缓冲，整屏切换时绘制完一整帧再交给送屏任务。反应炉动效使用同一流程，只提交发生变化的区域。离开首页时暂停动效。音量、亮度、会话和国内外切换都在 `Settings` 中。

## 源码结构

| 路径 | 职责 |
| --- | --- |
| `main/` | ESP-NOW 遥控、LVGL 页面及圆屏和触摸适配 |
| `main/ui/` | 圆屏首页、状态映射、主题和按钮组件 |
| `components/sugarat_board/` | Sugarat 电源键、屏幕、触摸、I2S 麦克风和扬声器 |
| `components/sugarat_voice/` | Jarvis 模型、Realtime 会话和播放队列 |
| `third_party/agent_link/` | 内置 Agent Link SDK，来源 `277420e`，附 MIT 许可 |
| `../common/servo_radio/` | 本仓库内 Sugarat 与 ESP32-C3 共用的舵机协议 |

本项目使用自带的 SDK 和板级驱动，外部依赖由 ESP-IDF 组件管理器按 `dependencies.lock` 下载。

在仓库根目录执行 `.\amoled-1.75\ui-preview\render.ps1 -Board Sugarat` 可生成原生主屏和设置页预览，输出到 `sugarat/build/ui-preview-renders/`。首页的暗底图和亮芯源于 Sugarat Reactor 主控的 `reactor_close.rgb565` 和 `reactor_open.rgb565`。项目内的素材已转换为 LVGL 使用的字节序。暗图去掉面罩控制箭头，亮图提取中心并柔化边缘。

## 编译和烧录

使用 ESP-IDF 6.1。换板时，在两边的 CMake 配置中分别用 `-DSERVO_PEER_MAC=...` 指定对方的 Wi-Fi STA MAC。

从本仓库根目录依次运行：

```powershell
idf.py -C esp32c3 build
idf.py -C esp32c3 -p COM21 app-flash
idf.py -C sugarat build
idf.py -C sugarat -p COM18 flash
```

首次安装语音功能需要对 Sugarat 执行完整 `flash`，编译生成的 Jarvis 模型和新分区表会一起写入。两路舵机的角度控制仍由 ESP32-C3 接收端执行。之后仅更新 Sugarat 应用代码时可用 `app-flash`。
