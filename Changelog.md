# Changelog

## 2026-05 No.0 - P0 Foundation And Main Entry

已完成项：

- 将占位 `CMakeLists.txt` 替换为真实 Qt5/CMake 工程，目标为 `typegame.exe`。
- CMake 优先使用 WPS 提供的 Qt5：
  `C:\Users\Administrator\Documents\AllPrograms2\WPS\thirdparty_install`。

> 后续完成开发后替换为使用默认环境，便于在别的环境下编译。

- 新增并验证 `build_win.bat`，可在 VS2019 `x64_x86` 环境下构建并部署运行时依赖。
- 生成 `build\vs2019-x64\Release\typegame.exe`。
- 新增主窗口入口页，支持 Apple 和 Space 入口及页面切换。
- Apple 当前为资源背景空场景；Space 当前为占位页面。
- 新增 `resources/typegame.qrc`，注册现有图片/音频资源和应用图标资源。
- 新增 `ResourceService`，集中管理语义资源 ID 到 qrc alias 的映射。
- 新增三态按钮素材裁剪基础能力：默认横向 `Normal | Hover | Pressed` 三帧。
- 新增 `translations/typegame_zh_CN.ts`，构建时生成并部署 `.qm`。
- 新增 `TranslationService`，按系统语言加载中文翻译。
- 现有 UI 文本均通过 Qt 翻译机制调用。