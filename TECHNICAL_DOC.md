# TypeGame 技术说明文档

## 1. 项目概述

TypeGame 是一个基于 Qt5/C++ 的桌面打字训练游戏，最终交付程序为 `typegame.exe`。项目在同一个可执行程序内实现两个子游戏：

- 拯救苹果：玩家输入苹果上的字母，阻止苹果掉落到失败线以下。
- 太空大战：玩家输入敌机上的字母发射制导子弹，并可开启奖励词模式恢复生命。

项目目标不是只完成界面展示，而是交付一个可以构建、可以测试、可以解释、可以上传后复现的完整工程。最终版本包含 GUI、命令行测试模式、资源打包、翻译、静态检查脚本、覆盖率脚本、启动性能验证和文档说明。

## 2. 开发与运行环境

| 项目 | 说明 |
| --- | --- |
| 操作系统 | Windows |
| 编译器 | Visual Studio 2019 MSVC |
| 构建系统 | CMake 3.16+ |
| GUI 框架 | Qt5 |
| Qt 模块 | Widgets、Multimedia、Network、Test、LinguistTools |
| 测试框架 | Qt Test + CTest |
| 可选工具 | cppcheck、OpenCppCoverage |

项目必须使用 Qt5。上传版 `build_win.bat` 不写死本机 Qt 路径，而是从 `Qt5_DIR`、`QTDIR`、`CMAKE_PREFIX_PATH` 或 PATH 中的 Qt5 `qmake` 解析 Qt5。若机器默认 Qt 是 Qt6，脚本会明确拒绝误用 Qt6。

## 3. 构建方式

推荐从 Visual Studio 2019 的 `x64_x86 Cross Tools Command Prompt for VS 2019` 运行：

```bat
set Qt5_DIR=C:\Qt\5.15.2\msvc2019_64\lib\cmake\Qt5
build_win.bat
```

脚本内部会执行：

1. 解析 Qt5 环境。
2. 配置 `build\vs2019-x64`。
3. 构建 Release 版本的 `typegame`。
4. 使用当前 Qt5 对应的 `windeployqt` 部署依赖。
5. 复制部分 vcpkg 形态 Qt 运行时依赖。

手动构建命令：

```bat
cmake -S . -B build\vs2019-x64 -G "Visual Studio 16 2019" -A x64 -DQt5_DIR=%Qt5_DIR%
cmake --build build\vs2019-x64 --config Release --target typegame
```

生成结果：

```text
build\vs2019-x64\Release\typegame.exe
```

`build*/`、`.sln`、`.vcxproj`、`Debug*/`、`Release*/` 属于生成文件，不应提交。

> 脚本会尝试解析多个Qt的路径，具体的可见仓库内的Readme.md的构建说明。

## 4. 总体架构

项目采用 MVC 加共享 common 模块。
![Structure](docs/flowchart.png)

主要目录职责：

| 目录 | 职责 |
| --- | --- |
| `src/app` | 应用入口、主窗口、主菜单和页面切换 |
| `src/apple` | Apple 模型、控制器、视图和命令行 runner |
| `src/space` | Space 模型、控制器、视图、高分榜、奖励词 provider 和命令行 runner |
| `src/common` | 资源、音频、配置、随机、状态机、测试 I/O、公共 UI 控件 |
| `resources` | 图片、声音、Wordbank 和 qrc 清单 |
| `translations` | Qt Linguist 翻译文件 |
| `tests/unit` | Qt Test 单元测试与兼容性测试 |
| `scripts` | cppcheck、覆盖率、启动性能和 Qt5 环境解析脚本 |

## 5. 分层原则

模型层负责规则和状态，不依赖 QWidget。

- `AppleModel` 管理苹果实体、成功/失败、准确率、失败线、过关失败状态。
- `SpaceModel` 管理敌机、子弹、自机、生命、分数、难度、奖励词输入状态。

控制器层负责流程推进和外部输入。

- 使用 QTimer 驱动帧推进和生成逻辑。
- 接收键盘输入并转发给模型。
- 根据模型结果发出视图事件，例如刷新、播放音效、显示奖励词。

视图层负责绘制和交互。

- 绘制背景、按钮、HUD、实体动画和弹窗。
- 不直接修改核心规则。
- 不让文件 I/O、网络或音频初始化阻塞战斗帧。

共享层负责复用能力。

- `ResourceService`：资源 ID 到 qrc alias 的统一映射、pixmap/icon 缓存、精灵图裁剪、缺失资源占位。
- `AudioService`：背景音乐、音效注册、音量、暂停恢复和缺失声音容错。
- `JsonConfig` 与 `JsonTestIo`：命令行 JSON 配置读写和错误聚合。
- `LetterDeck`、`SpawnLaneDeck`、`WeightedDeck`：公平随机与短期重复控制。
- `StateStripButton`、`SpriteSlider`、`SettingsDialogHelpers`、`SceneGeometry`：Apple/Space 共用 UI 行为。

## 6. 关键设计模式

### 6.1 MVC

Apple 和 Space 都使用 Model-Controller-View 分层。这样可以让核心规则脱离 UI 测试，也能让命令行测试模式复用同一套模型逻辑。

示例：

- `AppleTestRunner` 直接使用 `AppleModel` 模拟输入和时间推进。
- `SpaceTestRunner` 直接使用 `SpaceModel` 验证战斗、生命、升级和奖励词。
- GUI 只是一种交互入口，不是规则唯一入口。

### 6.2 Strategy

奖励词来源通过 `WordProvider` 接口抽象：

- `SiliconFlowWordProvider`：在线调用 SiliconFlow Chat Completions。
- `LocalWordProvider`：从打包的 `resources/Wordbank/*.txt` 中提取本地词。

Space 控制器只依赖接口，不关心词来自网络还是本地文件。网络失败、API key 缺失或模型输出非法时，可以自然降级到本地词库。

### 6.3 显式状态机

项目中状态都用明确枚举表达，避免靠布尔变量组合推断状态。

- Apple：Idle、Playing、Paused、End。
- Space：Initial、Playing、Paused、End。
- 共享：`GameLifecycle` 负责开始、暂停、恢复、结束和重置的基础状态转移。

好处是非法操作可以被安全忽略。例如未开始时暂停不会进入异常状态，GameOver 后 resume 不会恢复战斗。

### 6.4 共享服务

资源和音频被集中管理，避免在不同视图里散落硬编码路径或重复初始化。

- 图片和声音全部通过 qrc 加载。
- 缺失资源返回占位图或禁用对应音效，不导致崩溃。
- 精灵图由共享接口裁剪，按钮和飞机动画不会把整张 strip 直接绘制出来。

### 6.5 公平随机牌堆

`LetterDeck`、`SpawnLaneDeck` 和 `WeightedDeck` 使用类似“抽牌后放回队尾”的方式降低短期重复。

- 字母不会纯随机连续集中出现。
- Apple/Space 仍在模型层二次排除当前可见字母，保证同屏唯一。
- Space 敌机类型可以保持 5:1 的飞机/陨石比例，同时减少短期连发。

## 7. Apple 实现说明

### 7.1 游戏规则

- 点击 Start 后开始生成苹果。
- 每个苹果有唯一大写字母。
- 正确输入对应字母后移除苹果并增加成功数。
- 错误输入不会移除苹果。
- 苹果达到当前场景高度 70% 的失败线后计失败，并进入破碎动画。
- 成功数达到目标数量则过关。
- 失败次数达到上限并完成破碎动画后游戏结束。

### 7.2 失败线与动画

失败线由模型按照当前逻辑场景高度计算，开发调试阶段设置了一个红色虚线，最终发布时已删除。苹果触线后先保留短暂停顿，再显示坏苹果淡出/放大，直到动画结束才释放该字母。

保留破碎苹果字母的原因：玩家仍能看到这个字母，如果立刻生成同字母新苹果，会造成视觉重复和输入歧义。

### 7.3 设置流程

Apple 设置包括：

- 等级
- 最大苹果数
- 过关目标
- 失败上限
- 音效开关

设置弹窗使用参考素材背景、共享 slider + spinbox 控件和共享 OK/Cancel/Default 按钮布局。游戏中修改设置时，会询问是否立即重开；取消立即重开则当前局保持旧设置，新设置延后到下一局生效。

## 8. Space 实现说明

### 8.1 游戏规则

- Space 标题页点击 Start 进入战斗。
- 敌机和陨石从屏幕上方生成。
- 普通敌机围绕屏幕中心线平滑摆动。
- 陨石慢速垂直下落。
- 玩家飞船在底部自动左右移动。
- 输入敌机字母会发射制导子弹。
- 子弹命中后敌人进入爆炸动画，爆炸结束后加分。
- 碰撞玩家飞船会扣生命。
- 敌机落底离开屏幕后同样扣 1 点生命，但不结算击毁分。
- 生命从 18 开始，降到 0 进入 GameOver。

### 8.2 制导子弹

子弹不是每帧直接转向敌人，而是用转向加速度逐步调整速度方向。这样运动更自然，也避免出现瞬间吸附的生硬效果。为了保证高难度下仍可命中高速横漂敌机，子弹速度和转向能力会随当前速度等级增强。

### 8.3 设置流程：

Space 设置包括：

- 最大敌机数量
- 敌机速度等级
- 升级间隔
- 奖励模式开关
- 奖励单词领域

设置弹窗使用参考素材背景、共享 slider + spinbox 控件和共享 OK/Cancel/Default 按钮布局。游戏中修改设置时，会询问是否立即重开；取消立即重开则当前局保持旧设置，新设置延后到下一局生效。

关于奖励单词领域：可从随机、金融、医疗、科研、科技、旅行、文化等里面挑选。

### 8.3 难度升级

HUD 显示分数、生命、速度等级和升级倒计时。倒计时归零后：

- 当前有效速度等级提升。
- 活跃敌机垂直速度提升。
- 普通敌机横向速度上限和加速度提升。
- 倒计时重置。

运动积分会把较大的 elapsed 拆成小步推进，避免暂停恢复或测试大步长导致敌机瞬间跳变。

### 8.4 奖励词模式

奖励词模式开启后，系统会周期性生成短英文词。玩家输入完整奖励词后生命恢复到 18。

在线路径：

- 使用 SiliconFlow Chat Completions。
- 主模型为 `THUDM/GLM-4-9B-0414`。
- fallback 模型为 `Qwen/Qwen3-8B`。
- 提示词会限制领域和单词长度。
- 返回结果会去掉 `<think>`、标签、标点、`word:` 等包装，再进行纯字母和长度校验。

降级路径：

- API key 缺失、网络失败、超时、模型输出非法时，使用本地 Wordbank。
- 命令行测试永远不构造在线 provider，不依赖网络。

输入仲裁：

- 如果按键同时是奖励词下一个字母和敌机字母，一次输入同时推进奖励词并向敌机开火。
- 如果按键只推进奖励词，不扣错键分。
- 如果按键既不是奖励词也不是敌机，才按普通错键扣分。

### 8.5 高分榜

GameOver 后，如果当前分数能进入前九名，会提示输入名字。空名字保存为 `anonymous`，取消则不登记。高分榜使用 JSON 存到本地 AppData 目录，不写入项目源码目录。

## 9. 性能优化

项目验收要求主窗口 3 秒内出现，并尽量把冷启动控制在 200 ms 内。当前版本做了以下优化：

- `MainWindow` 初始只创建主菜单，不立即构造 Apple/Space 完整页面。
- 主菜单先显示轻量 UI，正式图标、logo、缩略图和字体细化延迟 100 ms 补全。
- 游戏 pixmap 通过 idle 队列逐张预热，而不是启动时一次性解码全部资源。
- Space 标题页不立即加载高分榜、LLM 配置、Wordbank 或音频后端。
- 点击 Space Start 后不立即远端预取奖励词。
- Space 音频只在标题、暂停、GameOver 等非战斗状态分片预热，Playing 帧路径不创建音频对象。

这些优化解决了进入 Space 和点击 Start 后的明显卡顿问题，尤其避免“敌机先动几帧后画面冻结”的音频初始化卡顿。

## 10. 资源与翻译

所有资源通过 `resources/typegame.qrc` 打包：

- 图片资源位于 `resources/Apple/Images`、`resources/Space/Images`、`resources/Common/Images`。
- 声音资源位于 `resources/Apple/Sounds`、`resources/Space/Sounds`、`resources/Common/Sounds`。
- 本地奖励词语料位于 `resources/Wordbank`。

运行时代码不使用图片/声音绝对路径。视图通过 `ResourceService` 的语义资源 ID 请求资源。

用户可见文本通过 `tr()` 或等价 Qt 翻译机制管理，并收集到 `translations/typegame_zh_CN.ts`。构建时会生成 `.qm` 文件并部署。

## 11. 命令行测试模式

命令格式：

```text
typegame.exe <game_name> --test --input <config_file> --output <result_file>
```

支持：

- `game_name=apple`
- `game_name=space`

Apple 输入 JSON 支持确定性字母、输入序列、设置、测试时长、随机种子、生成位置和速度序列。输出包含游戏名、设置、输入摘要、轮次结果、统计和错误列表。

Space 输入 JSON 支持确定性字母、本地奖励词、设置、场景、测试时长、tick 和随机种子。输出包含游戏名、设置、输入摘要、coverage、轮次结果、统计和错误列表，并明确报告 `networkEnabled: false`。

命令行测试的价值：

- 不构造 QWidget，适合自动化。
- 不依赖网络，结果稳定。
- 与 GUI 共用模型逻辑，能验证核心规则。
- 输出 JSON 可作为作业验收证据。

## 12. 自动化验证

单元测试指 `tests/unit` 下的 Qt Test 自动化测试。测试代码不通过人工操作界面，而是直接调用 Apple/Space 的 Model、命令行 runner 和 common 工具类，因此可以在提交前稳定验证核心规则。

覆盖率使用 OpenCppCoverage 统计，当前口径是非 UI 可测逻辑的行覆盖率，即“测试执行过的源码行数 / 被纳入统计的源码行数”。脚本排除了主要 QWidget/Controller 绘制路径，重点证明可测试核心逻辑是否超过 80%，但不替代截图、DPI 和人工 UI 检查。

常用命令：

```bat
ctest --test-dir build\vs2019-x64 -C Release --output-on-failure
```

```powershell
powershell -ExecutionPolicy Bypass -File scripts\run_cppcheck.ps1
```

```bat
scripts\run_coverage_win.bat build\vs2019-x64 RelWithDebInfo
```

已覆盖的主要测试点：

- Apple 设置归一化、状态切换、字母唯一、计分、准确率、70% 失败线。
- Apple 命令行 JSON 读取、非法输入、脚本回放和输出失败。
- Space 敌机生成、运动、子弹追踪、碰撞、生命、GameOver、升级。
- Space 奖励词校验、本地 fallback、输入仲裁、命令行无网络。
- Space 高分榜排序、保存加载、视图路由。
- 主窗口启动、资源 fallback、主流分辨率和 DPI 几何检查。

2026-05-07 最终本地记录：

- Release build 通过。
- CTest 10/10 通过。
- cppcheck 无 warning/performance/portability 可操作输出。
- Apple CLI 样例 3/3 通过。
- Space CLI 样例 3/3 通过，且 `networkEnabled: false`。
- OpenCppCoverage 非 UI 行覆盖率为 80.74%（3797/4703 lines），超过 80% 要求。
- 最终代码规范复查已完成：跨平台路径拼接改为 `QDir::filePath()` 等 Qt 路径 API；基础类型常量优先使用 `constexpr`；未发现高危 C 函数、`NULL`、中文硬编码字符串、超过 500 行函数或未受保护的共享线程变量；保留的 Windows API 均由 `Q_OS_WIN` 隔离，其中 `nativeEvent(..., long *pResult)` 是 Qt5 override 签名要求。

## 13. 已知限制

- 当前 `typegame.exe` 使用 console subsystem，便于命令行测试输出和退出码；从资源管理器打开时可能看到短暂控制台窗口。
- 本提交按演示要求内置开发者 SiliconFlow API key；如果该 key 失效或被移除，会使用本地 Wordbank。
- Space 如果非常快点击 Start，第一局可能先无音效，直到后续非战斗状态完成音频预热。这是为了优先保证战斗画面不卡顿。


## 14. 结论

最终版本满足项目的核心交付目标：同一 Qt5 工程生成 `typegame.exe`，包含 Apple 和 Space 两个完整游戏；核心逻辑可测试，命令行模式可自动验证；资源、翻译、构建脚本和文档均整理到可上传状态；同时处理了性能、重复代码、LLM 降级和本机路径去除等交付风险。

## 15. 运行截图

### 主菜单

启动 `typegame.exe` 后进入主菜单，左侧为拯救苹果、右侧为太空大战。页面按需懒创建，首帧只显示轻量 UI，图标和缩略图延迟补全。

![主菜单](docs/screenshots/main_menu.png)

### 拯救苹果

苹果从屏幕上方下落，输入对应字母即可消掉。失败阈值为场景高度的 70%，超出后进入破碎动画。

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

战斗画面中，敌机从左右两侧带出生并围绕中心线摆动，陨石保持慢速垂直下落。玩家飞船自动左右移动并在边界反向。输入敌机下方的字母即可发射制导子弹追踪目标，命中后进入爆炸动画并结算分数；敌机碰撞玩家或落底离屏都会扣生命。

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
