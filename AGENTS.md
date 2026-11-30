# Sugarat 固件交付

- 每次完成 Sugarat 固件改动后，用 ESP-IDF 6.1 复用 `sugarat/build`，以 1–2 个任务编译并生成 `sugarat/build/sugarat-full.bin`。设置 `IDF_PY_BUILD_JOBS=2` 后，从仓库根目录运行 `idf.py -C sugarat merge-bin -o sugarat-full.bin`。
- 根据构建生成的烧录清单校验完整镜像包含引导程序、分区表、应用和 Jarvis 模型，并在回复中给出固件包的绝对路径。
