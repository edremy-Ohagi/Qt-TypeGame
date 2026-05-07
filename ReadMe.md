# TypeGame 金山打字通 Qt 大作业

TypeGame 是一个 Qt5/C++ 桌面打字游戏项目，最终生成 `typegame.exe`。项目包含一个主入口和两个完整游戏：

- 拯救苹果：输入苹果上的字母，阻止苹果落到失败线。
- 太空大战：输入敌机字母发射制导子弹，躲过生命耗尽，并可开启 LLM/本地词库奖励词模式。

项目重点不是只做界面复刻，而是把规则、界面、资源、命令行测试、自动化验证和最终交付脚本整理成一个可构建、可测试、可说明的工程。

## 技术文档

技术文档在 README 基础上进一步介绍了以下内容：

- MVC 分层原则与各层职责边界（模型不依赖 QWidget、控制器驱动帧推进与输入、视图不阻塞战斗帧）
- 设计模式的具体解释与示例：Strategy（奖励词 provider 抽象）、显式状态机（非法操作安全忽略）、公平随机牌堆
- Apple 核心实现细节：失败线动画、破碎期间字母占用逻辑、设置变更即时/延后生效流程
- Space 核心实现细节：制导子弹转向加速度机制、难度升级数值调整、奖励词输入仲裁（同键同时推进奖励词和开火）、高分榜存储与前九名筛选
- 性能优化的逐项理由：懒创建、idle 预热、音频分片初始化、延迟远端预取
- 命令行测试模式的输入输出
- 覆盖率统计和验证范围

MD格式版：[TECHNICAL_DOC.md](TECHNICAL_DOC.md)

在线云文档版：[【金山文档 | WPS云文档】 中国地质大学（武汉）_邱彬_打字通游戏技术文档](https://cug.kdocs.cn/l/cgCaxWoABjX1)

在线Word版：[【金山文档 | WPS云文档】 中国地质大学（武汉）_邱彬_打字通游戏技术文档](https://cug.kdocs.cn/l/cubOwZ6Nookr)

另见：[Changelog.md](Changelog.md) 详细更改记录，内有更详细但有点杂乱的记录。

## 运行截图

### 主菜单

启动 `typegame.exe` 后进入主菜单，左侧为拯救苹果、右侧为太空大战。页面按需懒创建，首帧只显示轻量 UI，图标和缩略图延迟补全。

![主菜单](docs/screenshots/main_menu.png)

### 拯救苹果

苹果从屏幕上方下落，输入对应字母即可消掉。失败阈值为场景高度的 70%，超出后进入破碎动画。
另，最终完成版于右下角增加了显示进度的苹果篮子。
| 空闲等待 | 游戏运行中 |
| --- | --- |
| ![空闲等待](docs/screenshots/apple_idle.png) | ![游戏运行中](docs/screenshots/apple_running.png) |

游戏过程中可暂停查看当前得分，也可随时退出。暂停时隐藏苹果，避免玩家观察答案。

| 暂停菜单 |
| --- |
| ![暂停菜单](docs/screenshots/apple_pause.png) |

设置界面支持调整等级等选项。设置变更可选择立即生效或等下一局。

| 设置界面 | 设置确认 |
| --- | --- |
| ![设置界面](docs/screenshots/apple_settings_default.png) | ![设置确认](docs/screenshots/apple_confirm_settings.png) |

### 太空大战

标题页提供开始游戏、设置和高分榜入口。

| 标题页 |
| --- |
| ![标题页](docs/screenshots/space_title.png) |

战斗画面中，敌机从左右两侧带出生并围绕中心线摆动，陨石保持慢速垂直下落。玩家飞船自动左右移动并在边界反向。输入敌机下方的字母即可发射制导子弹追踪目标，命中后进入爆炸动画并结算分数。

| 战斗画面 | 射击命中 |
| --- | --- |
| ![战斗画面](docs/screenshots/space_battle.png) | ![射击命中](docs/screenshots/space_battle_shooting.png) |

奖励词模式开启后，画面中出现红色 bonus 单词。正确输入 bonus 单词可恢复生命，远端使用 SiliconFlow LLM 生成词汇，离线时降级到本地 Wordbank 词库。

| 奖励词输入 |
| --- |
| ![奖励词](docs/screenshots/space_bonus.png) |

生命归零进入 GameOver，符合条件时登记高分。积分榜展示历史前九名成绩。

| 积分榜 | 登记姓名 |
| --- | --- |
| ![积分榜](docs/screenshots/space_highscore.png) | ![登记姓名](docs/screenshots/space_highscore_reg.png) |

设置界面支持音量调节和奖励词模式开关，奖励词可进一步选择领域。

| 设置界面 | 奖励词领域设置 |
| --- | --- |
| ![设置](docs/screenshots/space_settings.png) | ![领域设置](docs/screenshots/space_bonus_area_settings.png) |

## 功能概览

- 一个 Qt5/CMake 工程，目标程序为 `typegame.exe`。
- 主菜单可以进入 Apple 和 Space，页面按需懒创建，降低启动压力。
- Apple 实现开始、暂停、继续、结束、设置、胜负结果、音效和命令行测试。
- Apple 右下角使用 `APPLE_BASKET` 和 `APPLE_SMALL` 绘制进度篮，成功数越高篮中小苹果越多。
- Space 实现标题页、暂停菜单、设置、高分榜、GameOver、敌机/陨石、制导子弹、自动飞船、难度升级、生命、计分、音效和奖励词模式。
- Space 奖励词模式支持 SiliconFlow 异步请求、领域选择、远端词缓存、本地 Wordbank fallback、最近词排重、输入仲裁和满血恢复。
- 所有图片/声音通过 `resources/typegame.qrc` 打包，并由 `ResourceService` 通过语义资源 ID 读取。
- Apple/Space 命令行测试模式使用 JSON 输入输出，测试不依赖 GUI 或网络。
- Qt Test + CTest 覆盖模型、命令行 runner、视图路由和兼容性检查。
- 提供 `build_win.bat` 一键 Windows 构建脚本。

## 环境要求

- Windows
- Visual Studio 2019，建议从 `x64_x86 Cross Tools Command Prompt for VS 2019` 运行构建脚本
- CMake 3.16 或更高
- Qt5，包含 `Widgets`、`Multimedia`、`Network`、`Test`、`LinguistTools`
- 可选：OpenCppCoverage，用于覆盖率报告
- 可选：cppcheck，用于静态检查

项目使用金山提供的Qt5。目前的 `build_win.bat` 会从以下来源解析 Qt5：

- `Qt5_DIR`：指向包含 `Qt5Config.cmake` 的目录
- `QTDIR`：指向 Qt5 安装根目录
- `CMAKE_PREFIX_PATH`：包含 Qt5 安装根目录
- PATH 中的 Qt5 `qmake`

示例：

```bat
set Qt5_DIR=C:\Qt\5.15.2\msvc2019_64\lib\cmake\Qt5
build_win.bat
```

或：

```bat
set QTDIR=C:\Qt\5.15.2\msvc2019_64
build_win.bat
```

如果需要使用本机 WPS Qt 包，可以显式传入 CMake 参数 `TYPEGAME_WPS_THIRDPARTY_ROOT`；本仓库不再提交本机绝对路径。

## 构建

一键 Release 构建：

```bat
build_win.bat
```

脚本会完成：

- 解析 Qt5 环境
- 配置 `build\vs2019-x64`
- 构建 `typegame`
- 调用当前 Qt5 对应的 `windeployqt`
- 复制部分 vcpkg 形态 Qt 运行时依赖

手动 CMake 构建：

```bat
cmake -S . -B build\vs2019-x64 -G "Visual Studio 16 2019" -A x64 -DQt5_DIR=%Qt5_DIR%
cmake --build build\vs2019-x64 --config Release --target typegame
```

构建产物位于：

```text
build\vs2019-x64\Release\typegame.exe
```

`build*/`、`.sln`、`.vcxproj`、`Debug*/`、`Release*/` 等生成文件不应提交。

## 运行

GUI 模式：

```bat
build\vs2019-x64\Release\typegame.exe
```

Apple 命令行测试：

```bat
build\vs2019-x64\Release\typegame.exe apple --test --input config\apple_test_config.example.json --output build\vs2019-x64\apple_result.json
```

Space 命令行测试：

```bat
build\vs2019-x64\Release\typegame.exe space --test --input config\space_test_config.example.json --output build\vs2019-x64\space_result.json
```

命令行测试会输出 JSON 报告，并返回可用于脚本判断的退出码。Space 命令行奖励词测试只使用本地确定性 `rewardWords`，不会调用网络。

## LLM 奖励词配置

Space 奖励模式在线请求使用 SiliconFlow Chat Completions：

- 主模型：`THUDM/GLM-4-9B-0414`
- fallback：`Qwen/Qwen3-8B`
- endpoint：`https://api.siliconflow.cn/v1/chat/completions`
- `enableThinking=false`

该提交版本包含了项目开发者邱彬的硅基流动 API key。如果有自己的 API key，可以用以下方式配置：

1. 设置环境变量：

```bat
set TYPEGAME_SILICONFLOW_API_KEY=你的-key
```

2. 或复制并修改示例配置：

```bat
copy config\llm_config.example.json config\llm_config.json
```

然后在 `config\llm_config.json` 中填入自己的 `apiKey`。

即使没有 API key，Space 奖励模式也会降级到打包的 `resources/Wordbank/*.txt` 本地词库，游戏不会因为网络失败而中断。

## 测试与质量检查

这里的单元测试指 `tests/unit` 中用 Qt Test 编写的自动化测试。它们直接调用 Model、命令行 runner 和 common 工具类，不需要人工点击 GUI，用来提前验证计分、状态切换、碰撞、奖励词、JSON 输入输出等规则。

覆盖率由 OpenCppCoverage 统计，口径是“非 UI 可测逻辑的行覆盖率”：执行过的源码行数除以被纳入统计的源码行数。视图绘制和 QWidget 交互不计入这个数字，避免 UI 代码把核心逻辑指标混在一起。

完整 CTest：

```bat
ctest --test-dir build\vs2019-x64 -C Release --output-on-failure
```

只跑非 UI 测试：

```bat
ctest --test-dir build\vs2019-x64 -C Release -L non_ui --output-on-failure
```

cppcheck：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\run_cppcheck.ps1
```

启动性能脚本：

```powershell
powershell -ExecutionPolicy Bypass -File scripts\run_startup_performance_win.ps1 -BuildDir build\vs2019-x64 -Config Release
```

覆盖率脚本：

```bat
scripts\run_coverage_win.bat build\vs2019-x64 RelWithDebInfo
```

2026-05-08 最终本地验证结果：

- Release build 通过
- CTest 10/10 通过
- cppcheck 无可操作 warning/performance/portability 输出
- Apple CLI 样例 3/3 通过
- Space CLI 样例 3/3 通过，且 `networkEnabled: false`
- OpenCppCoverage 非 UI 行覆盖率为 80.47%（3807/4731 lines），超过 80% 要求
- `app_compat_test` 覆盖 100%、125%、150%、175%、200% DPI 缩放和 1366x768、1920x1080、2560x1440、3840x2160 几何检查
- 动态验收复查：Release GUI 主菜单空闲采样最大工作集约 36.38 MB、最大私有内存约 14.34 MB、CPU 采样增量为 0；启动性能脚本 5 轮最大 MainWindow 构造 11 ms、最大 first expose 94 ms，低于 200 ms 预算
- 最终代码规范复查已完成：文件路径拼接已改用 `QDir::filePath()` 等 Qt 路径 API，基础类型常量已优先使用 `constexpr`，未发现高危 C 函数、`NULL`、中文硬编码字符串、超过 500 行函数或未受保护的共享线程变量；保留的 Windows API 均在 `Q_OS_WIN` 下隔离。

## 架构概览

项目采用 MVC 加共享 common 模块：

![flowchart](docs/flowchart.png)

主要目录：

| 目录 | 职责 |
| --- | --- |
| `src/app` | 应用入口、主菜单、页面切换 |
| `src/apple` | Apple 模型、控制器、视图、命令行 runner |
| `src/space` | Space 模型、控制器、视图、高分榜、奖励词 provider、命令行 runner |
| `src/common` | 资源、音频、配置、随机、公平字母、命令行测试、公共 UI 控件 |
| `resources` | 图片、声音、Wordbank 和 qrc 资源清单 |
| `translations` | Qt Linguist 翻译文件 |
| `tests/unit` | Qt Test 单元测试和兼容性测试 |
| `scripts` | 构建辅助、覆盖率、cppcheck、启动性能脚本 |

## 使用的设计模式

- MVC：模型只处理规则和状态；控制器处理计时、输入和流程；视图负责绘制和交互。
- Strategy：`WordProvider` 统一远端 SiliconFlow 和本地 Wordbank；Space 输入奖励词时不依赖具体 provider。
- Explicit State Machine：Apple 和 Space 生命周期都通过明确状态保护非法操作。
- Singleton：`ResourceService` 作为只读资源映射和 pixmap 缓存入口；`Logger` 作为进程级日志入口。
- Reusable UI Component：`StateStripButton`、`SpriteSlider`、`SettingsDialogHelpers`、`SceneGeometry` 复用 Apple/Space 的重复 UI 逻辑。
- Fair Deck：`LetterDeck`、`SpawnLaneDeck`、`WeightedDeck` 用轻量牌堆降低短期随机重复，同时保留交互模式随机性。

## 关键实现点

### Apple

- 苹果从屏幕上方生成，并按当前等级下落。
- 同屏 Falling 和 Breaking 苹果继续占用字母，避免动画仍可见时重复生成同字母。
- 失败阈值固定为当前场景高度的 70%，达到后进入破碎动画。
- 暂停时隐藏苹果，避免玩家暂停观察答案。
- 设置变更时支持立即重开或延后到下一局。

### Space

- 普通敌机从左右侧带出生，围绕中心线平滑摆动。
- 陨石保持慢速垂直下落。
- 玩家飞船自动左右移动并在边界反向，不接受手动控制。
- 子弹使用转向加速度追踪目标，不每帧瞬间吸附敌机方向。
- 命中后进入爆炸动画，爆炸完成后结算分数。
- 敌机与玩家飞船碰撞或落底离开屏幕后都会扣 1 点生命；落底不结算击毁分。
- 生命归零进入 GameOver，符合条件时登记前九名高分。
- 奖励词输入和敌机输入在模型层仲裁：同键可同时推进奖励词和发射子弹。

### 性能

- 主窗口懒创建 Apple/Space 页面。
- 主菜单首帧先显示轻量 UI，图标和缩略图延迟补全。
- 游戏 pixmap 启动后按 idle 分片预热。
- Space 音频只在标题、暂停、GameOver 等非战斗状态分片预热，Playing 帧路径不创建音频后端。
- Space 开局不再立即触发远端奖励词预取，避免 HTTPS/provider 初始化打断第一批战斗帧。

## 已知限制

- `typegame.exe` 当前使用 console subsystem，便于命令行测试返回 stdout 和退出码；从资源管理器启动时可能短暂闪过控制台。详见 [issues.md](issues.md)。
- 本提交按演示要求内置开发者 SiliconFlow API key；如果该 key 失效或被移除，会自动使用本地 Wordbank。
- Space 快速进入战斗时可能先无声音，等回到非战斗状态完成音频预热后恢复音效。这是为了避免战斗帧卡顿。
- 截图是当前本地 Release 构建截图，不代表所有 DPI 下的最终肉眼效果；自动测试已经覆盖主要 DPI/分辨率几何约束。


## 相关文档

- [TECHNICAL_DOC.md](TECHNICAL_DOC.md)：技术文档（md格式）
- [Changelog.md](Changelog.md)：详细阶段变更记录
- [issues.md](issues.md)：已知遗留问题
