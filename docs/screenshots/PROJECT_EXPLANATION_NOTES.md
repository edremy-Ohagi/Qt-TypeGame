# TypeGame 项目讲解提纲

这份文档用于最终答辩、代码走查或面试式讲解。建议讲解时先讲整体架构，再讲两个游戏的核心规则，最后讲测试、性能和风险处理。

## 1. 一分钟版本

TypeGame 是一个 Qt5/C++ 打字游戏项目，生成一个 `typegame.exe`。主菜单里包含两个游戏：拯救苹果和太空大战。

我把项目按 MVC 分层实现：模型层只处理游戏规则，控制器处理计时器、输入和流程，视图只负责绘制和交互。这样 Apple 和 Space 的核心逻辑可以脱离 UI 做 Qt Test 和命令行 JSON 测试。

项目还实现了资源统一管理、音频统一管理、设置弹窗复用、状态机、奖励词 LLM provider、Wordbank fallback、高分榜、DPI/分辨率兼容测试、cppcheck 和覆盖率脚本。最终上传前移除了本机 Qt 绝对路径，构建脚本改为从环境变量或 Qt5 qmake 解析 Qt5。

## 2. 三分钟讲解顺序

1. 先打开主界面，说明一个程序里集成 Apple 和 Space。
2. 说明架构：`src/app` 是入口，`src/apple` 和 `src/space` 是两个业务模块，`src/common` 是共享能力。
3. 说明 Apple：唯一字母、70% 失败线、破碎动画、暂停隐藏苹果、设置立即重开或延后。
4. 说明 Space：敌机/陨石、自动飞船、制导子弹、落底/碰撞扣生命、生命 18、难度升级、GameOver、高分榜。
5. 说明奖励词：在线 SiliconFlow + 本地 Wordbank fallback，网络失败不影响游戏。
6. 说明质量：命令行测试、Qt Test、CTest、cppcheck、OpenCppCoverage、启动性能和 DPI 检查。
7. 说明交付：`build_win.bat` 不写死本机路径，按演示要求保留开发者 API key，生成文件不提交。

## 3. 五分钟详细讲解稿

### 3.1 项目定位

这个项目是一个 Qt5/C++ 桌面打字游戏。作业要求最终生成 `typegame.exe`，并实现两个游戏：Apple 和 Space。我没有把它做成单个界面堆逻辑，而是按工程化方式拆成可测试的模块。

### 3.2 架构

整体是 MVC：

- Model：保存实体、分数、生命、状态和规则。
- Controller：用 QTimer 推进帧、生成实体、处理键盘输入。
- View：绘制背景、按钮、HUD、动画和弹窗。

模型层不依赖 QWidget，所以命令行测试和单元测试可以直接调用模型。这样如果 UI 出问题，规则仍然能通过测试定位。

共享 common 模块提供：

- `ResourceService` 统一加载 qrc 资源。
- `AudioService` 统一处理背景音乐和音效。
- `LetterDeck` 等公平随机工具避免短期重复。
- `JsonTestIo` 和 `JsonConfig` 统一命令行 JSON 读写。
- `StateStripButton`、`SpriteSlider`、`SettingsDialogHelpers` 复用 UI 控件。

### 3.3 Apple 重点

Apple 的核心是字母唯一和失败线。

苹果生成时，模型会排除所有仍可见苹果的字母，包括正在破碎动画中的苹果。这样不会出现屏幕上同时看到两个相同字母。

失败线是当前场景高度的 70%。苹果触线后不是立刻消失，而是进入破碎动画；动画结束后再移除并释放字母。视图层现在不再画红色调试线，最终效果更像正式游戏。

设置弹窗支持等级、最大苹果数、目标成功数、失败上限和音效。游戏中修改设置时会询问是否立即重开；如果用户取消立即重开，新设置会延后到下一局。

### 3.4 Space 重点

Space 的重点是运动、子弹和奖励词。

普通敌机会从左右侧进入，然后围绕屏幕中心线平滑摆动；陨石则慢速竖直下落。玩家飞船在底部自动左右移动，玩家不能手动控制飞船。敌机碰撞玩家或落底离屏都会扣 1 点生命，生命从 18 开始。

按下敌机字母后，模型会生成一颗制导子弹。子弹不会直接瞬间转向敌机，而是通过转向加速度逐步调整方向。这样轨迹更自然，也符合“追踪但不是瞬移”的效果。

难度升级通过倒计时触发。升级后敌机速度、横向运动能力和子弹追踪能力都会提高，保持游戏可玩性。

GameOver 后如果分数能进前九名，会提示输入名字并保存到本地 AppData JSON 文件。

### 3.5 LLM 奖励词

奖励词模式通过 `WordProvider` 接口隔离来源。在线 provider 使用 SiliconFlow，主模型是 `THUDM/GLM-4-9B-0414`，fallback 是 `Qwen/Qwen3-8B`。本地 provider 从打包的 Wordbank 文本里提取短英文词。

控制器优先消费在线缓存，失败时立刻用本地词，不让游戏等待网络。命令行测试永远不构造在线 provider，所以测试结果稳定。

输入奖励词时有仲裁逻辑：如果一个按键既推进奖励词，又命中敌机，就同时生效；如果只推进奖励词，不扣错键分；完全无关的输入才扣分。

### 3.6 性能处理

项目中出现过 Space 进入或开局卡顿。最终处理方式是把重资源加载从关键帧路径移出去：

- 主窗口懒创建 Apple/Space 页面。
- 主菜单先显示轻量 UI，图片延后补齐。
- pixmap 按 idle 队列逐张预热。
- Space 标题页不提前同步读高分榜、LLM 配置、Wordbank 或音频后端。
- Space Start 后不立即远程预取奖励词。
- 音频只在标题、暂停、GameOver 这些非战斗状态分片预热，Playing 状态不创建音频对象。

这样解决了敌机先动几帧后画面突然冻结的问题。

### 3.7 测试和质量

测试分三类：

- Qt Test：模型和部分视图行为。
- CTest：统一调度所有测试。
- 命令行 JSON 测试：`typegame.exe apple/space --test --input ... --output ...`。

这里的单测主要是自动调用 Model 和 runner，不靠人工点界面。覆盖率指 OpenCppCoverage 统计出的非 UI 源码行覆盖率，也就是测试跑到的源码行数占可测逻辑源码行数的比例。

Apple 和 Space 命令行样例都能稳定输出 `3/3 passed`；Space 命令行测试明确报告 `networkEnabled: false`，不依赖 API key。覆盖率脚本使用 OpenCppCoverage，2026-05-07 复测的非 UI 行覆盖率为 80.74%（3797/4703 lines），超过 80% 要求。cppcheck 脚本覆盖 warning、performance、portability 检查。

## 4. 可以重点展示的代码点

| 主题 | 文件 |
| --- | --- |
| 主窗口和懒加载 | `src/app/main_window.cc` |
| Apple 核心规则 | `src/apple/apple_model.cc` |
| Apple 流程控制 | `src/apple/apple_controller.cc` |
| Space 核心规则 | `src/space/space_model.cc` |
| Space 流程控制 | `src/space/space_controller.cc` |
| Space 绘制和音频预热 | `src/space/space_view.cc` |
| LLM 和 Wordbank | `src/space/word_provider.cc` |
| 高分榜 | `src/space/space_high_score.cc` |
| 资源服务 | `src/common/resources/resource_service.cc` |
| 音频服务 | `src/common/audio/audio_service.cc` |
| 命令行 JSON I/O | `src/common/test/json_test_io.cc` |

## 5. 常见问题回答

### 为什么不用两个 exe？

作业要求最终生成 `typegame.exe`，所以 Apple 和 Space 都集成在同一个 Qt 工程里。主窗口负责入口和页面切换。

### 为什么模型不直接播放音效？

模型应该只关心规则和状态。如果模型直接播放音效，就会依赖 Qt Multimedia，也会让命令行测试和单元测试难以稳定运行。现在模型只产生事件，视图/控制器再处理音频。

### 为什么奖励词要有本地 fallback？

LLM 请求有网络、API key、超时、模型输出格式不稳定等风险。游戏不能因为这些失败而卡住或崩溃，所以必须有本地 Wordbank fallback。

### 为什么 Space 开始后可能第一局先没有声音？

这是为了解决战斗中音频后端初始化导致的明显卡顿。音频会在非战斗状态分片预热，优先保证游戏画面流畅。

### 为什么需要命令行测试模式？

GUI 自动化很难稳定验证所有规则。命令行模式可以直接跑模型逻辑，输入输出都是 JSON，适合验收、回归测试和脚本化验证。

### 为什么构建脚本不用本机 Qt 路径？

源码上传后其他人机器没有我的本机 Qt 安装目录。上传版脚本通过环境变量或 Qt5 qmake 解析 Qt5，更适合复现构建。

### 如果机器只有 Qt6 怎么办？

本项目按 Qt5 开发和验证，构建脚本会拒绝 Qt6。需要安装 Qt5 或配置可用的 Qt5 环境变量。

## 6. 调试经历可讲点

### 6.1 Space 开局卡顿

现象：点击 Start 后敌机先动一小会儿，画面突然卡住。

定位：不是模型计算问题，而是音频初始化被延后到了战斗开始后的前几帧，导致 GUI 线程创建音频后端和加载 wav。

处理：Playing 状态不再创建音频对象，音频改到标题、暂停、GameOver 状态分片预热；初始敌机生成不再触发音效信号；开局不立即远程预取奖励词。

### 6.2 重复代码抽取

问题：Apple/Space runner、设置弹窗、场景比例计算存在重复实现，后续容易发生质量漂移。

处理：抽取 `JsonTestIo`、`SettingsDialogHelpers`、`SceneGeometry` 等共享模块。重复逻辑统一后，Apple/Space 行为更一致，也符合金山规范中避免重复代码的要求。

### 6.3 API key 和本机路径

问题：上传前发现构建脚本依赖本机绝对路径，配置文件存在真实 API key 需要明确交付口径。

处理：构建脚本改为环境解析 Qt5；本机脚本备份为被忽略的 `build_win_local.bat`；本次提交按演示要求保留开发者 API key，同时保留环境变量覆盖和本地词库降级。

## 7. 手动演示建议

演示 Apple：

1. 打开主菜单，进入拯救苹果。
2. 点击 Start，输入屏幕上苹果字母。
3. 按 Pause，说明暂停时苹果隐藏。
4. 打开 Settings，展示 slider + spinbox 和设置变更确认。

演示 Space：

1. 打开太空大战标题页。
2. 点击 Start，展示敌机运动和子弹追踪。
3. 输入错误字母，观察扣分。
4. 等待或触发奖励词，展示红蓝前后缀和满血恢复。
5. 打开 High Score，展示本地高分榜。

演示测试：

```bat
ctest --test-dir build\vs2019-x64 -C Release --output-on-failure
```

```bat
build\vs2019-x64\Release\typegame.exe space --test --input config\space_test_config.example.json --output build\vs2019-x64\space_result.json
```

## 8. 上传前检查清单

- `build_win.bat` 使用环境 Qt5，不写死本机路径。
- `build_win_local.bat` 不提交。
- `build*/` 不提交。
- `.sln`、`.vcxproj` 不提交。
- `config/llm_config.json` 按演示要求包含开发者 SiliconFlow API key。
- `config/llm_config.example.json` 使用占位 key。
- `ReadMe.md`、`TECHNICAL_DOC.md`、`PROJECT_EXPLANATION_NOTES.md` 和截图目录已更新。
- CTest 和 cppcheck 至少在最终提交前跑一次。

## 9. 收尾结论

答辩时可以强调三个关键词：

- 可玩：两个游戏都有完整流程、设置、音效、结果和 Space 高分榜。
- 可测：模型逻辑和命令行测试能自动验证，不依赖手动点击。
- 可交付：Qt5 构建脚本去本机化，资源 qrc 打包，文档、截图和上传注意事项齐全。
