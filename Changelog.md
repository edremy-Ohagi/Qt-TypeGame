# Changelog

## 2026-05 No.1 - P0 Apple Completion

已完成项：

- 完成 Apple 最小可玩和完整玩法闭环：进入 Apple 页面后默认停留在 Idle，不点击 Start 不生成苹果；点击 Start 后重置模型、启动计时器、生成苹果并进入 Playing。
- 实现 Apple MVC 分层：`AppleModel` 负责状态、苹果实体、成功/失败/准确率和规则；`AppleController` 负责 QTimer、生成、下落、输入匹配、暂停和结束；`AppleView` 负责绘制背景、苹果、字母、按钮、设置弹窗和结果弹窗。
- 实现 Apple 状态机：支持 `Idle`、`Playing`、`Paused`、`End`；非法状态操作会安全忽略，例如未开始时暂停不会改变状态，End 后 resume 不会恢复游戏。
- 实现苹果生成规则：苹果从背景上方生成，使用有效 X 范围，保留左右边距，避免出现在背景外。
- 实现可见字母不重复：模型通过 `availableLetters()` 排除当前活跃苹果字母，`spawnApple()` 再次校验字母合法性和唯一性，保证同屏 Falling/Breaking 苹果不会共享同一个字母。
- 实现字母公平随机机制：新增 `AppleLetterDeck`，内部维护 A-Z 队列；每次从队列前 5 个可用字母中按随机值选择一个，取出后放到队尾。这样避免纯随机下某些字母短时间高频出现，同时仍保留轻量随机性和 O(26) 的稳定开销。
- 实现输入匹配：按下字母键时仅匹配 Falling 状态的苹果；匹配成功会移除苹果、增加成功数；错误输入不移除苹果，也不改变成功/失败统计。
- 实现失败线规则：失败阈值为当前 Apple 背景逻辑高度的 70%，模型中常量为 `0.70`；苹果达到阈值后计失败，并进入 Breaking 状态。
- 实现红线停顿和碎裂动画：苹果触及失败线后先停在红线位置，随后显示坏苹果图并淡出/放大；模型中碎裂生命周期为 0.70 秒，视图中前 0.20 秒保持正常苹果停顿。
- 实现成功/失败统计和准确率：`accuracy = success / (success + failure) * 100%`，无输入/失败时返回 0。
- 实现过关/失败结束：成功数达到目标数量进入 End 并弹出过关结果；失败次数达到失败上限后等待碎裂动画结束再进入 End 并弹出失败结果。
- 实现设置弹窗：支持等级、最大苹果数、过关数、失败数、音效开关；等级、最大苹果数、过关数和失败数均使用滑块+数字框双向同步输入；过关数限制为 10-1000，失败数限制为 5-50，最大可见苹果限制为 1-5，等级限制为 1-10。
- 实现设置确认后的流程：设置变更后询问是否立即重开；选择立即重开会按新配置开始新游戏；打开设置期间若游戏正在进行会自动暂停，取消立即重开时本局继续使用旧配置，新配置保存为下一局游戏生效。
- 实现暂停/继续：暂停会停止下落和生成计时器、暂停背景音乐，并隐藏当前苹果；继续会恢复状态、计时器和绘制。
- 实现退出确认：退出 Apple 前弹确认框；游戏中打开确认框会先暂停，取消后恢复，确认后重置 Apple 并返回主菜单。
- 实现音效开关：背景音乐通过 `QMediaPlayer/QMediaPlaylist` 管理，输入音效通过 `QSoundEffect` 管理；关闭音效会停止背景音乐并禁止输入音效播放。
- 实现 Apple UI 资源化按钮：底部 Start、Settings、Pause、End、Exit 使用 qrc 中三态图片条，按 `Normal | Hover | Pressed` 横向三帧裁剪绘制。
- 实现 Apple 背景比例锁定：主窗口在 Windows `WM_SIZING` 中约束 4:3 比例，避免 resizeEvent 里反复改尺寸导致拖拽时闪回原大小。
- 实现 Apple 按钮随背景缩放定位：按钮坐标以 800x600 背景逻辑坐标为基准，再按当前 scene scale 缩放，窗口变化时保持相对背景位置。
- 实现苹果下落初速度随机化：基础速度为 `84.0 + level * 18.0`，每个苹果使用 `QRandomGenerator::global()->bounded(75, 126)` 生成 75%-125% 的速度系数，使同一关内不同苹果保持各自匀速但速度略有差异。
- 实现 Apple 命令行测试模式：支持 `typegame.exe apple --test --input <json> --output <json>`，不构造 Qt Widgets，直接使用 `AppleModel` 做确定性模拟。
- 实现 Apple CLI 可控配置：输入 JSON 支持 `letters`、可选 `inputs`、`settings`、`testGameDuration`、`randomSeed`、`spawnXs`、`speedFactors`、`tickMilliseconds`、`inputIntervalMs` 和 `testConfig`。
- 实现 Apple CLI 三种测试轮次：`AllCorrect`、`WithErrors`、`AllWrong`；输出 JSON 包含 `allPassed`、`gameName`、`modeStats`、`result`、`settings`、`inputSequenceSummary`、`rounds` 和 `errors`。
- 修复 Apple CLI 脚本输入统计：当配置提供 `inputs` 时，测试轮按脚本回放计算期望正确/错误输入，不再和自动生成输入的 WithErrors 统计混算。
- 修复 Apple CLI accuracy comparison：输出中的 accuracy comparison 现在为实际值/期望值，而不是实际值和自身比较。
- 新增示例配置 `config/apple_test_config.example.json`，覆盖确定性字母序列、设置项、随机种子、生成位置序列、速度系数序列和三种测试轮次。
- 补充 Apple 核心逻辑单元测试：覆盖设置归一化、状态切换、公平字母队列、同屏字母唯一、成功统计、准确率、70% 失败线、碎裂后移除、失败上限结束。
- 补充 Apple 命令行测试单元测试：覆盖三种生成模式、无效 JSON、缺少 letters、脚本输入回放、输出路径不可写和结果 JSON 写出。
- 完成主界面 Apple 收尾：左上角 logo 和标题区域移除额外 Qt 渐变块，保留底层 banner，使 logo/title 叠在 banner 之上且自身背景透明。

## 2026-04 No.0 - P0 Foundation And Main Entry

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
