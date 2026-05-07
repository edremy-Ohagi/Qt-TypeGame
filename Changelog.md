# Changelog

## 2026-05 No.6 - Final Repair, Space Audio And Reward API Stabilization

已完成项：

- 完成最终 P2 文档收尾阶段：根目录 `ReadMe.md` 已从占位说明扩展为完整交付 README，覆盖项目概览、截图、功能清单、Qt5 环境要求、上传版构建方式、GUI/命令行运行方式、LLM 奖励词配置、测试与质量检查、架构图、设计模式、关键实现点、性能优化、已知限制和上传注意事项。README 中明确说明 `build_win.bat` 通过环境解析 Qt5，`build_win_local.bat`、`build*/` 和 Visual Studio 生成文件不应上传；本次提交按演示要求保留开发者 API key 配置。
- 新增并填写 `TECHNICAL_DOC.md`：文档按最终技术说明口径整理了运行环境、构建流程、MVC 总体架构、目录职责、分层原则、共享 common 模块、设计模式、Apple 规则实现、Space 战斗实现、LLM 奖励词策略、性能优化、资源与翻译、命令行测试、自动化验证、安全上传约束和已知限制。该文档可作为作业提交的技术说明，也能用于检查实现是否覆盖验收标准。
- 新增 `PROJECT_EXPLANATION_NOTES.md`：整理了一分钟、三分钟和五分钟讲解稿，适合答辩或代码走查使用。内容包括项目定位、MVC 架构、Apple/Space 关键规则、LLM reward provider 和 Wordbank fallback、Space 开局卡顿的定位与修复、重复代码抽取、API key/本机路径处理、常见问题回答、代码重点展示文件和手动演示顺序。
- 新增最终截图材料：在 `docs/screenshots/` 下保存本地 Release 构建截图，包括 `main_menu.png`、`apple_idle.png`、`apple_running.png`、`space_title.png` 和 `space_battle.png`。README 已嵌入主菜单、Apple 运行、Space 标题和 Space 战斗截图；`docs/screenshots/README.md` 说明每张截图对应的场景与用途。
- 更新 P2 任务状态：`.User/llm-docs/TASKS.md` 中 Documentation And Interview Prep 的 README、技术文档、截图、项目讲解说明均已标记完成，并记录实际产物路径和覆盖内容。至此 P2 文档收尾不再保留未完成条目。
- 上传前 API key 说明同步到文档：README、技术说明和答辩提纲均说明本次提交按演示要求保留开发者 SiliconFlow API key；仍支持通过 `TYPEGAME_SILICONFLOW_API_KEY` 环境变量覆盖，示例配置只保留占位 key。
- 补齐 Apple 参考稿右下角篮子进度：`AppleView` 现在绘制 `APPLE_BASKET`，并根据成功数/目标成功数把 `APPLE_SMALL` 小苹果分为 0-5 档放入篮内；该效果只属于视图层进度反馈，不改变 AppleModel 的过关、失败和准确率规则。
- 优化 Space 首次奖励词和重复词体验：Space 会延迟预热本地 Wordbank provider；如果处于标题、暂停或 GameOver 等非战斗状态，也会预热 SiliconFlow provider 配置，避免第一次奖励词触发时才加载词库或构造网络对象；控制器保留最近 24 个已显示奖励词，本地 fallback 与远端 LLM 请求都会排除这些词，prompt 也会明确要求避开最近词，降低固定领域下 `INFLATION`、`PROFIT` 或随机领域下同一高频词反复出现的概率。
- 完成最终修补阶段的范围收束：代码修补阶段没有越界进入 README/技术文档/GIF 等 P2 文档任务，而是先集中处理 Apple/Space 已实现功能的收尾、稳定性、性能和奖励词 API 可用性问题；随后按用户确认进入 P2 文档收尾，并把对应状态更新到 `TASKS.md` 与验收说明中。
- 完成最终上传前的构建脚本去本机化：`build_win.bat` 不再写死本机 WPS Qt 绝对路径，而是通过 `scripts/resolve_qt5_env.bat` 从 `Qt5_DIR`、`QTDIR`、`CMAKE_PREFIX_PATH` 或 PATH 中的 Qt5 `qmake` 定位 Qt5。脚本会明确提示 Qt6 不兼容，避免下载者机器上 PATH 默认 Qt6 时误配成功；配置时向 CMake 传入解析出的 `Qt5_DIR` 和 `CMAKE_PREFIX_PATH`，构建后继续用对应 Qt5 的 `windeployqt` 部署运行时依赖。
- 保留本机 WPS Qt 构建备份但避免误提交：原先写死本机 WPS 路径的 `build_win.bat` 已备份为 `build_win_local.bat`，并加入 `.gitignore`，用于本机快速构建但不应上传。提交用的 `build_win.bat`、`CMakeLists.txt` 和覆盖率脚本都不再依赖个人用户目录下的绝对路径。
- 调整 CMake 的 Qt 定位策略：`CMakeLists.txt` 现在默认只要求 Qt5，不再默认强制 WPS 绝对路径；如确实要复现本机 WPS 包，可显式传入 `TYPEGAME_WPS_THIRDPARTY_ROOT`，必要时再打开 `TYPEGAME_REQUIRE_WPS_QT5` 做根路径校验。这样既保留项目必须使用 Qt5 的要求，也让源码上传后能在其他 Qt5/MSVC2019 环境自行配置。
- 同步覆盖率脚本的 Qt 定位方式：`scripts/run_coverage_win.bat` 改为复用同一个 Qt5 环境解析脚本，不再写死 WPS vcpkg bin 路径；OpenCppCoverage 的默认安装目录探测保留，Qt DLL 解析则使用当前解析出的 Qt5 bin。
- 隐藏 Apple 70% 高度红色虚线：Apple 的失败阈值仍然在模型层按当前窗口高度 70% 严格计算，苹果达到该线会触发失败和破碎流程；但视图层不再绘制原先用于调试/观察的红色虚线，最终界面更接近正式游戏画面，不暴露内部规则辅助线。
- 检查并巩固缺失资源不崩溃策略：图片统一通过 `ResourceService` 的语义资源 ID 和 qrc alias 读取，缺失图片会返回安全占位 pixmap/icon 并记录 warning；音频通过共享 `AudioService` 注册和播放，缺失声音只禁用对应音效并记录 warning，不影响游戏继续运行。兼容性测试中也覆盖了缺失资源 fallback pixmap/icon 不崩溃路径。
- 修正状态条/精灵图使用方式：公共按钮、Space 菜单按钮、OK/Cancel/Default 等三态横向 strip 不再作为整张图直接塞进 `QIcon` 或控件背景，而是通过 `ResourceService::statePixmap()` 或 `StateStripButton` 按 `Normal | Hover | Pressed` 裁剪。通用 slider handle `SLIDER_SLIDER.png` 被确认为 `Normal | Pressed` 两帧精灵图，Apple/Space 设置页滑块手柄现在使用共享裁剪式 slider 控件，避免把两帧图整体绘制出来。
- 修复 Apple/Space 设置界面右侧数字越界问题：设置页数值项改成 slider + spinbox 的规范组合，数值控件宽度增大并被拉回 setup 背景内部；自动化视图测试也增加了设置控件保持在对话框内的断言，减少 DPI 或窗口尺寸变化下数字框贴边/越界风险。
- 抽取和复用公平随机工具：保留共享 `LetterDeck` 作为 Apple/Space 字母分配唯一实现，避免两个游戏各自维护重复逻辑；新增 `RandomSource` 作为交互模式下的随机入口，避免直接散落调用全局随机；新增 `SpawnLaneDeck` 对水平生成区域做短期轮转，降低 Apple 苹果或 Space 敌机连续出现在相近 X 区域的概率；新增 `WeightedDeck<T>` 支持“加权但轮转”的选择，解决 Space 敌机类型和奖励词随机领域短期重复的问题。
- 保持 LetterDeck 的模型级安全兜底：`LetterDeck` 负责降低短期重复，但 Apple/Space 模型仍独立排除当前可见实体字母。Apple 会保留 Falling 和 Breaking 苹果字母直到碎裂移除；Space 会保留 Active 和 Exploding 敌人字母直到爆炸结束，防止动画仍可见时生成相同字母。
- 调整 Space 敌机类型概率并避免纯随机连发：Space 敌机类型通过 `WeightedDeck<SpaceEnemyType>` 使用 5 个 Aircraft 与 1 个 Meteor 的牌堆比例，整体仍偏向飞机，满足游玩样稿中“飞机比例更高、陨石出现率不要过低但也不要主导”的目标；牌堆抽中后会轮转到队尾，降低短时间内纯随机导致连续陨石或连续同类型的概率。
- 优化 Apple 和 Space 的水平生成分布：Apple 苹果生成 X 和 Space 敌机生成 X 使用 `SpawnLaneDeck` 进行分区轮转，既保留每条 lane 内部 jitter，又避免短时间内大量实体反复刷在同一水平位置。Space 普通敌机还额外避开中心生成带，从左右侧切入后再围绕中心线摆动，画面和玩法节奏更清晰。
- 优化 Space 随机奖励领域：当奖励领域设置为 Random 时，不再每次纯随机选领域，而是使用 `WeightedDeck<QString>` 在具体领域列表中公平轮转。这样不会破坏随机性，也不会让某个领域短时间反复出现；如果用户手动指定 Finance/Medicine/Science 等领域，则在线请求和本地词库都会按指定领域走。
- 抽取共享音频服务：Apple 和 Space 的音频播放都走 `common/audio/AudioService`，由服务统一注册多路音效、循环背景音乐、音量、暂停/恢复和缺失声音容错。模型层只发 gameplay event，不直接依赖音频对象；视图层按状态调用服务，符合模型/视图职责分离。
- 接入 Space 音频资源：Space 现在注册并播放 `SPACE_BG.wav` 背景音乐、`SPACE_SHOOT.wav` 射击/正确输入音效、`SPACE_BLAST.wav` 爆炸音效、`SPACE_PLANEOUT.wav` 敌人生成音效、`SPACE_WORDOUT.wav` 奖励词出现音效和 `UPGRADE.wav` 升级音效。音效由 `SpaceController` 发出的 `bulletFired`、`enemySpawned`、`enemyExplosionStarted`、`rewardWordSpawned`、`difficultyUpgraded` 等信号驱动，避免把音频逻辑放进模型。
- 降低 Space 刷怪音效堆叠：敌人生成音效改为最多每 5 秒播放一次，并降低 `SPACE_PLANEOUT.wav` 对应音量。这样在敌人频繁刷新的高难度场景中，不会每个敌人都触发叠加音效，也不会造成刺耳或“鬼畜”的播放效果。
- Space 音频初始化从“战斗中补加载”改为“非战斗分片预热”：进入 Space 标题页后不会同步构造完整音频后端，而是在标题、暂停或 GameOver 等非战斗状态下延迟约 180 ms 开始预热；预热按背景音乐、射击音效、爆炸音效、敌机生成音效、奖励词音效、升级音效 6 个步骤逐项执行，每步之间留出 idle 间隔，避免一次性创建 `QMediaPlayer`、`QMediaPlaylist` 和多个 `QSoundEffect` 造成 UI 卡顿。
- 修复 Space 点击 Start 后敌机先动几帧再卡住的问题：之前为了避免“开始前卡顿”把音频初始化延后到开局后约 100 ms，实际效果是在战斗开始后加载音频文件和音频后端，导致画面中途冻结。现在 `SpaceView::updateAudioState()` 在 Playing 状态不会创建音频对象，也不会注册或加载音效；如果用户进入 Space 后立刻点 Start，当前战斗先保持无声，等返回标题、暂停或 GameOver 时再继续预热音频，从根源上避免战斗帧期间执行音频资源初始化。
- 调整 Space 首批敌机生成的视图通知：`SpaceController::startGame()` 生成初始敌机时改为 `spawnEnemy(false)`，只更新模型和最终场景，不为每个初始敌机发送 `enemySpawned` 音效信号。这样开局第一帧不会因为刷怪音效去触发音频服务创建，也减少多次无意义的 `sceneChanged()`。
- 修复主界面进入 Space 的明显卡顿：Space 标题入口不再同步加载高分榜文件、LLM 配置、在线/本地词库 provider 或音频后端；高分榜只在打开高分榜或 GameOver 需要登记时读取，奖励词 provider 改为非战斗 idle 预热或奖励流程按需使用。主窗口的延迟资源预热队列补充了 Space 标题页/菜单页资源，让首屏进入更顺滑。
- 保持主启动性能优化策略：主窗口继续懒创建 Apple/Space 页面，先显示轻量主菜单，正式 app icon、logo、缩略图和字体细化延后应用；游戏 pixmap 通过 idle 分片逐张预热，避免启动后集中解码多张背景和精灵图造成 UI 瞬间卡顿。
- 加快 Space 奖励词滚动速度：默认 `rewardWordSpeed` 从 118 调整到 132 scene pixels/s，奖励词在画面中移动稍快，降低提示词停留过久的拖沓感；命令行示例或显式配置仍可覆盖该速度，测试路径保持确定性。
- 放宽奖励词默认长度上限：默认 `rewardWordMaximumLength` 从 8 调整为 10，使常见 API 输出如 `EXPERIMENT` 不会仅因 9-10 个字母被误判无效。归一化逻辑仍限制在 3 到 12 个字母之间，并要求纯英文字母。
- 加固奖励词回复解析：远端模型回复会先移除 `<think>...</think>` 块，再移除 HTML/类标签、引号、括号、冒号、标点和 `word:` / `answer:` 等通用包装词。解析仍只接受唯一有效候选词；如果模型返回多个有意义候选词，仍会拒绝并走 fallback，避免把解释性文本误当成游戏词。
- 完成 SiliconFlow provider fallback 模型链：`SiliconFlowWordProvider` 会按主模型加 `fallbackModels` 构造请求队列。主模型超时、网络错误、HTTP 错误、JSON 无法解析、返回词非法或命中排除词时，会继续尝试下一个 fallback；所有模型失败后才发出 `wordFailed`，由控制器保持本地词库降级。
- 实测并重选奖励词模型：按同一短词提示词测试 `Qwen/Qwen3.5-4B`、`deepseek-ai/DeepSeek-R1-0528-Qwen3-8B`、`Qwen/Qwen3-8B`、`THUDM/GLM-Z1-9B-0414`、`THUDM/GLM-4-9B-0414` 和 `Qwen/Qwen2.5-7B-Instruct`。结果显示 `Qwen/Qwen3.5-4B` 多次 10 秒超时，DeepSeek R1 候选后续多领域请求超时，`THUDM/GLM-Z1-9B-0414` API 层报错，`Qwen/Qwen2.5-7B-Instruct` 出现过短无效输出；`THUDM/GLM-4-9B-0414` 多领域稳定返回且延迟约 0.2-0.4 秒，最终作为主模型，`Qwen/Qwen3-8B` 作为第一 fallback。
- 更新 LLM 配置：`config/llm_config.json` 与 `config/llm_config.example.json` 现在使用主模型 `THUDM/GLM-4-9B-0414`，fallback 为 `Qwen/Qwen3-8B`，超时回到 3000 ms，`enableThinking=false`，`maxTokens=12`，`temperature=0.3`，`topP=0.8`。示例配置继续使用占位 API key，不把真实 key 写进示例文件。
- 保持奖励词异步预取不阻塞，并移除开局即时预取：为了避免 HTTPS、LLM 配置读取、`QNetworkAccessManager` 初始化或 provider 构造在战斗开始后的前几帧抢占 UI 线程，`SpaceController::startGame()` 不再立即调用远端奖励词预取。奖励词仍然保持后台缓存策略：恢复游戏、奖励词计时触发、缓存不足或需要 fallback 时会异步补充远端词，最多缓存 3 个；真正需要奖励词时先消费远端缓存，缓存为空则立即用本地 Wordbank fallback，同时继续后台预取。远端词如果比本地 fallback 先回来，且当前仍在等待显示词，会直接填入画面；如果本地词已经显示，远端词会进缓存供下一轮使用，不会覆盖正在飞行的词。
- 处理奖励词迟到结果和状态切换：暂停期间计时器停止，迟到的远端词最多进入缓存，不会直接显示；Initial/End 状态、奖励模式关闭、领域或词长设置变化后，旧请求结果会被忽略或缓存被清空，避免旧领域、旧长度或游戏结束后的 API 返回误注入画面。
- 保持命令行测试模式无网络依赖：Space CLI reward 测试仍只使用输入 JSON 中的本地 `rewardWords`，不会构造 SiliconFlow provider，不读取在线 API，不受网络和密钥影响；输出继续报告 `networkEnabled: false`，满足命令行验收要求。
- 增加可选 live API 单测：`space_model_test` 中的 `liveSiliconFlowRequestWhenEnabled` 默认跳过，只有设置 `TYPEGAME_LIVE_LLM_TEST=1` 时才真实调用 SiliconFlow。该测试会读取当前配置，等待 `wordReady` 或 `wordFailed`，验证返回词符合当前最大长度和字母规则，用于人工确认交付配置可用。
- 更新 LLM 相关文档和验收说明：`.User/llm-docs/PROJECT_BRIEF.md`、`LLM_RULES.md`、`ARCHITECTURE.md`、`ACCEPTANCE_CRITERIA.md` 与 `TASKS.md` 已同步当前交付模型和 fallback 策略，避免文档继续指向旧的 `Qwen/Qwen3.5-4B` 或早期 DeepSeek 候选模型。
- 完成 P1 Quality 收尾项：`config/apple_test_output.example.json` 和 `config/space_test_output.example.json` 已通过 Release 命令行测试生成并纳入示例；`scripts/run_cppcheck.ps1` 使用 cppcheck 2.19.0 覆盖 `src` 与 `tests/unit` 的 warning/performance/portability 检查，脚本用显式 Qt 兼容宏处理 `QT_VERSION_CHECK` 和 `private slots:` 解析噪声，不再靠文件级 suppress 掩盖真实 warning。
- 修复 cppcheck 可操作告警：曾出现的 `freopen_s()` 返回值未检查告警已经修复；当前 cppcheck 空报告表示 warning/performance/portability 检查没有发现可操作问题，而不是关闭了这几类检查。
- 修正 Apple 准确率口径：准确率不再按 `success / (success + failure)` 计算，也不会因为玩家没有按键导致苹果掉落而下降；现在按用户有效输入计算，即正确命中次数 / 总有效字母输入次数。错误字母输入会进入分母并刷新统计栏，苹果掉落仍只影响失败数和失败上限。
- 扩展最终技术文档：`TECHNICAL_DOC.md` 新增成果概览、画面渲染与缩放说明、LLM 配置说明、命令行测试示例、自动化质量保障说明和动态验收标准对照表；其中渲染章节解释 800x600 逻辑场景、`SceneGeometry` 等比缩放、HUD/按钮布局、精灵图裁剪和 DPI 自动验证；Space 实现栏目重新整理小节编号，补充奖励词领域设置、Random 领域轮转、在线 prompt 与本地 Wordbank 按领域过滤、奖励词横向渲染和异步预取/降级策略。
- 完成动态验收复查：Release GUI 主菜单空闲采样 10 次，最大工作集约 36.38 MB、最大私有内存约 14.34 MB、CPU 采样增量为 0；启动性能脚本 5 轮最大 MainWindow 构造 11 ms、最大 first expose 94 ms，低于 200 ms 预算；Space CLI 样例 3/3 通过且 `networkEnabled: false`；重新运行 OpenCppCoverage 后非 UI 行覆盖率为 80.47%（3807/4731 lines）。
- 完成最终金山代码规范复查：按跨平台路径分隔符、平台数据类型、Windows API 隔离、`constexpr` 常量、重复代码、超长函数、多线程变量、高危 C 函数、`NULL`/`nullptr`、中文硬编码、DPI 适配和无用代码等条目重新扫描 `src` 与 `tests/unit`。实际修复了高分榜、日志、翻译目录、LLM 配置候选路径和相关单测里的文件路径拼接，改用 `QDir::filePath()`/`QDir` 组合；qrc 路径、URL、include 路径和显示用比例字符串不属于本条路径拼接问题。
- 同步常量规范收尾：将 `src` 和 `tests/unit` 中 namespace 作用域的基础类型常量从 `const int`、`const double`、`const char *` 等改为 `constexpr`。最终阶段没有强行把既有内部 `gs_` 常量统一改成大写命名，因为这属于大范围纯命名变更，风险主要是制造无意义 diff；如后续要求严格执行“非函数内部常量大写”，可单独做一次机械命名提交。
- 复核跨平台 API 保留项：当前 Windows API 调用仅保留在 `Q_OS_WIN` 隔离代码中，包括 console subsystem 下的 `FreeConsole()`、窗口 native event 处理和测试控制台辅助；`MainWindow::nativeEvent(..., long *pResult)` 中的 `long *` 是 Qt5 虚函数签名要求，不能替换为固定宽度整型而不破坏 override。
- 当前最终规范验证通过：Release build、CTest 10/10、cppcheck、Apple/Space CLI 样例和 `git diff --check` 均已通过；高危 C 函数、`NULL`、中文硬编码字符串、超过 500 行函数和未受保护的共享线程变量扫描未发现可操作问题。
- 当前自动验证通过：`cmake --build build\vs2019-x64 --config Release` 成功；`ctest --test-dir build\vs2019-x64 -C Release --output-on-failure` 通过 10/10；`powershell -ExecutionPolicy Bypass -File scripts\run_cppcheck.ps1` 返回 0 且无可操作输出；启用 `TYPEGAME_LIVE_LLM_TEST=1` 运行 `space_model_test.exe liveSiliconFlowRequestWhenEnabled` 能在约 0.4 秒内收到有效奖励词 `EXPERIMENT`。

## 2026-05 No.5 - Quality Coverage, UI Alignment And Startup Compatibility

已完成项：

- 完成阶段 12 的 Qt Test 与 CTest 集成：非 UI 核心逻辑继续使用 Qt Test 作为默认单元测试框架，`common_core_test`、`apple_model_test`、`space_model_test` 在 CMake/CTest 中标记为 `non_ui;unit`，可通过 `ctest -L non_ui` 单独运行。测试覆盖面对应验收文档中的核心区域，包括状态机切换、设置归一化与边界值、字母唯一性、生成边界、Apple 计分/准确率/70% 失败线、Space 移动/碰撞/生命、奖励词校验和降级、命令行 JSON 配置解析与结果写出。
- 增加兼容性测试目标 `app_compat_test`：该测试构造主窗口、等待首屏暴露、遍历资源服务中登记的 qrc 资源、验证 Apple/Space 控件在多分辨率下的几何关系，并补充延迟主菜单资源完成测试。延迟测试会等过 100 ms 的主菜单补全窗口，确认最终窗口图标和头部 logo 使用正式 `AppIcon`，Apple/Space 卡片按钮使用各自缩略图资源 ID，避免再次出现 `icon_menu` 被当成最终大图标显示的回归。
- 增加 OpenCppCoverage 覆盖率脚本：`scripts/run_coverage_win.bat` 会配置/构建测试目标，通过 OpenCppCoverage 执行 `ctest -L non_ui --output-on-failure`，导出 Cobertura/XML 和 HTML 报告，并在非 UI 行覆盖率低于 80% 时直接失败。脚本会优先使用 PATH 中的 OpenCppCoverage，也会探测默认安装目录，并补充当前解析出的 Qt5 bin 到运行时 PATH，减少 RelWithDebInfo 测试找不到 Qt DLL 的问题。
- 明确 OpenCppCoverage 的指标口径：本项目用它说明“非 UI 逻辑行覆盖率”是否超过 80%，可以作为阶段 12 覆盖率验收证据；它不能证明 UI 视觉、交互体验、线程卡顿或所有状态组合都已经被完整验证，所以 UI 对齐、启动流畅度和 DPI 适配仍保留人工手测项。
- 覆盖率结果已达标：2026-05-07 本地使用 `scripts/run_coverage_win.bat build\vs2019-x64 RelWithDebInfo` 复测，非 UI line coverage 为 80.74%（3797/4703 lines），超过 80% 目标。覆盖率统计不把 widget 级视觉测试当作主要依据，避免 UI 绘制代码把核心逻辑覆盖率口径混杂掉。
- 完成阶段 13 的 Apple 界面对齐补全：Apple 主场景保持参考图里的底部控制区，Start、Settings、Pause、End、Exit 继续使用 qrc 中三态状态条资源并裁剪绘制；Apple 设置界面不再是默认 Qt 空白弹窗，而是绘制参考 setup 背景，OK、Cancel、Default 按钮裁剪三态图并对齐到右下角背景槽位，同时保留项目要求的等级、最大苹果数、目标成功数、失败数和音效设置。
- 完成阶段 13 的 Space 界面对齐补全：Space 标题页使用参考主菜单背景和 Start、High Score、Option、Exit 菜单按钮；暂停菜单包含 Return、High Score、Option、Exit，其中 Exit 返回 Space 标题而不是外层启动器；HUD 保持左上 score、上方 life、右上升级倒计时/速度等级；Space 设置界面同样绘制参考 setup 背景，OK、Cancel、Default 右下角按钮和背景槽位对齐，同时保留最大敌机数、速度等级、升级间隔、奖励模式和奖励领域等项目要求控件。
- 完成奖励词和高分榜相关体验对齐：Space 奖励词横向飞行，已输入前缀使用红色、未输入后缀使用蓝色；奖励词输入与敌机输入仲裁在模型层处理，命中奖励词但没有敌机时不会扣错键分。高分榜作为可选项已实现：GameOver 后符合榜单条件时可输入名字，本地 JSON 持久化前九名，标题页/暂停页可进入榜单页并通过 Return 返回。
- 完成阶段 14 的启动性能测量口径：主窗口构造和首屏暴露分别测量。`app_compat_test` 使用 Qt 测试流程构造 `MainWindow` 并等待 window exposed，输出 `MainWindow construction completed in ... ms; first expose completed in ... ms`；`scripts/run_startup_performance_win.ps1` 负责多轮启动该测试、解析每轮构造时间和首屏暴露时间，并按 `-BudgetMs 200` 对硬指标 A/B 做失败判定。
- 首屏冷启动优化采用了懒加载和分阶段补全：启动时先创建轻量主菜单和基本文字/布局，不立即构造 Apple/Space 完整页面；进入 Apple 或 Space 时才创建对应 view/controller/model 视图树。正式 app icon、头部 logo、Apple/Space 缩略图和字体细化延后 100 ms 应用，减少首帧前的图片解码和缩放成本。`icon_menu` 只作为小尺寸启动实验资源保留，不作为最终头部/窗口图标；最终主界面会使用正式 `icon`/`AppIcon`。
- 为了资源加载性能，Apple/Space 主菜单卡片使用小尺寸缩略图资源，完整游戏背景和精灵资源不在主窗口构造阶段解码。项目中已登记 `AppleMenuThumbnail` 和 `SpaceMenuThumbnail` 资源，主菜单按钮通过 `menuThumbnailResourceId` property 保存自己的资源 ID，再由延迟补全逻辑读取 property 设置图标，避免 `createGameCard()` 的 `imageId` 参数被忽略、后续新增卡片时映射出错。
- 为了缓解 UI 阻塞，游戏资源预热从“一次性批量 preload 多张 pixmap”改为“启动后延迟，再每个 idle tick 只 preload 一张 pixmap”。实现上通过 `QTimer::singleShot(DEFERRED_GAME_PRELOAD_DELAY_MS, ...)` 启动队列，再用 `QTimer::singleShot(0, ...)` 逐张调用 `ResourceService::preloadPixmap()`。这样仍然利用 Qt 的 pixmap cache 降低进入游戏后的首次加载成本，但不会在首屏后短时间内连续解码多张背景/精灵导致明显卡顿。
- 没有采用后台线程 `QImage` 解码再转 `QPixmap` 的方案，原因是 Qt 的 `QPixmap` 属于 GUI/平台绘图资源，创建和使用通常应留在 GUI 线程；后台线程只能相对安全地处理 `QImage`，最终仍要回 GUI 线程转成 `QPixmap`。这个方案会引入双份内存、跨线程生命周期、缓存一致性和图像格式差异处理成本；在当前游戏资源规模下，分片 idle 预热更简单，风险更低，也更贴近 Qt widget 的线程规则。
- 完成阶段 14 的 DPI/分辨率自动验证：`app_compat_test` 在 CTest 中注册了 `QT_SCALE_FACTOR=1`、`1.25`、`1.5`、`1.75`、`2` 五组测试，并覆盖 1366x768、1920x1080、2560x1440、3840x2160 下 Apple/Space 控件几何关系和基本资源可用性。该自动测试能防止控件明显越界、资源缺失和 DPI 缩放下布局崩坏，但最终视觉观感仍需要在真实显示器上手动确认。
- 性能验证结果已记录：Release 构建下完整 `app_compat_test` 曾验证 64 个 qrc 资源用时 33 ms，并测得 `MainWindow` 构造 10 ms、首屏暴露 69 ms。`scripts/run_startup_performance_win.ps1` 在 100% 缩放跑 10 轮，最大构造时间 11 ms、最大首屏暴露 76 ms；125% 和 150% 缩放抽查首屏暴露均低于 93 ms，满足用户指定的 200 ms 硬指标 A/B。延迟视觉补全不是强制 200 ms 指标，但已经通过延后和分片降低对首屏的影响。
- 完成阶段 14 后的代码审查修复：删除了首屏后 225 ms 一次性批量预热的行为，改为逐张 idle 预热；新增主菜单延迟资源完成测试，防止最终 icon/thumbnail 回归；`createGameCard()` 不再丢弃 `imageId`，而是把资源 ID 存入按钮 property，延迟补全逻辑按按钮自身资源 ID 设置图标，减少添加或重排游戏卡片时的隐性耦合。
- 当前验证通过：`cmake --build build\vs2019-x64 --config Release` 成功；`ctest --test-dir build\vs2019-x64 -C Release --output-on-failure` 通过 10/10；Apple/Space CLI 样例均 3/3 通过；cppcheck 无可操作输出；`app_compat_test` 覆盖 5/5 DPI/分辨率组合；100%、125%、150% 缩放下的启动性能脚本均满足 200 ms 预算。

## 2026-05 No.4 - Space AI Reward Mode And Command-Line Test Hardening

已完成项：

- 实现 Space 奖励词提供器抽象：新增 `WordProvider` 接口，统一用 `requestWord()` 异步请求单词，并通过 `wordReady` / `wordFailed` 信号回传结果。`SpaceController` 只依赖接口和请求结构，不把网络请求、词库遍历或 JSON 解析塞进视图层，符合核心逻辑可测试、UI 不阻塞的要求。
- 实现奖励词标准化与校验：`NormalizeRewardWord()` 统一过滤奖励词，要求 3 到配置上限长度内的纯英文字母，返回大写形式；`ExtractRewardWord()` 只接受 LLM 回复中能解析出唯一合法单词的结果，避免把解释性文本、多个候选词、标点或数字混入游戏。
- 实现本地 Wordbank 降级词库：`LocalWordProvider` 从 qrc 的 `:/wordbank/*.txt` 读取 `resources/Wordbank/` 文章语料，按英文 token 提取候选词，过滤常见停用词和非法长度，再按文件名关键字归入 finance、medicine、science、technology、travel、culture、history、food、environment、art 等领域；如果 qrc 词库为空，则降级到内置太空主题短词列表，保证奖励模式不会因为资源异常直接失效。
- 实现 SiliconFlow 异步奖励词调用：`SiliconFlowWordProvider` 读取 `llm-config.json` / `llm_config.json` 或 `TYPEGAME_SILICONFLOW_API_KEY`，默认使用 `https://api.siliconflow.cn/v1/chat/completions`、模型 `Qwen/Qwen3.5-4B`、`stream=false`、`enable_thinking=false`、较小 `max_tokens` 和低温度参数，请求提示词明确要求“只返回一个指定领域、指定长度范围内的英文单词”。网络通过 `QNetworkAccessManager::post()` 发起，不阻塞 UI 线程。
- 实现 SiliconFlow 超时和失败降级：网络请求启动后由单次 `QTimer` 控制超时，超时会 abort 当前 reply 并发出 `wordFailed`；网络错误、JSON 解析失败、返回词不合法或命中排除列表也都会失败退出。实际出词流程不会等待网络结果，缓存未命中时立即请求本地词库，因此 LLM 慢、超时或未配置 API key 都不会卡住游戏。
- 实现后台异步预取和缓存优先策略：Space 恢复游戏、奖励相关设置变化、奖励词计时触发或缓存不足时会调用 `prefetchRewardWords()`，后台最多预取到 3 个远端奖励词。每次奖励词计时触发时，控制器先尝试消费 `m_cachedRemoteRewardWords`；缓存里合法词能生成则直接显示，同时继续补充预取。缓存没有可用词时，立即使用本地 Wordbank 词，同时后台继续预取 LLM 词给后续轮次使用。后续最终修补阶段已进一步移除 Start 开局路径上的即时远端预取，避免战斗第一批帧被 provider/HTTPS 初始化打断。
- 实现随机领域和用户领域选择：`SpaceSettings::rewardDomain` 默认 `random`；当设置为 random 时，每次请求会从具体领域列表中随机选一个领域交给 LLM 和本地词库。Space Option 对话框新增 Reward Domain 下拉框，支持 Random、Finance、Medicine、Science、Technology、Travel、Culture、History、Food、Environment、Art，用户选择会保存到设置并清空旧预取缓存，避免领域切换后继续用旧领域词。
- 实现奖励词横向飞行：`SpaceModel::spawnRewardWord()` 会在屏幕右侧外生成奖励词，按 `rewardWordSpeed` 向左移动；词条宽度按字母数和固定 padding 计算，离开左边界后自动清理。奖励词只在 Playing、奖励模式开启且当前没有活动奖励词时生成。
- 实现奖励词视觉区分：Space 绘制时把已输入前缀和未输入后缀拆开渲染，已输入部分使用红色，未输入部分使用蓝色，并带有阴影底字，玩家能清楚看到当前输入进度。
- 实现奖励输入与敌机输入仲裁：`SpaceModel::handleKey()` 会先推进奖励词，再查找同字母敌机。如果同一个按键既是奖励词下一个字母又命中敌机，则同一次输入既推进奖励词又发射子弹；如果只推进奖励词但没有敌机匹配，则标记为 `suppressedWrongInput`，不会扣错键分；如果既不是奖励词也不是敌机，才按普通错键扣分。
- 实现奖励完成效果：奖励词输入完成后会把生命恢复到 18 并清理当前奖励词。模型测试覆盖了受伤后完成 BOOST 恢复满生命，以及奖励词完成后能继续生成下一词。
- 实现命令行 Space 测试模式：`typegame.exe space --test --input <json> --output <json>` 已接入主命令行分发，`SpaceTestRunner` 不构造 QWidget，也不构造 SiliconFlow provider。输入 JSON 支持 deterministic `letters`、本地 `rewardWords`、`settings`、`scene`、`testGameDuration`、`tickMilliseconds`、`randomSeed` 和 combat/life/upgradeReward 轮次；输出 JSON 包含 `allPassed`、`gameName`、`modeStats`、`result`、`settings`、`inputSequenceSummary`、`coverage`、`rounds`、`errors`，并明确报告 `networkEnabled: false`。
- 实现 Space CLI 覆盖敌机、陨石、子弹、生命、升级和奖励词：Combat 轮生成敌机和陨石并验证制导子弹命中；Life 轮验证陨石碰撞扣 1 点生命；UpgradeReward 轮验证升级倒计时提升难度、奖励词完成恢复生命、奖励/敌机同字母仲裁能同时推进奖励词并发射子弹、奖励专用输入不会产生错键惩罚。
- 加固 Space CLI 配置和输出可靠性：runner 不再为了让测试过关而静默修改 settings；需要 Combat 轮时会要求 `maxVisibleEnemies >= 2`，需要 UpgradeReward 轮时会要求 `rewardEnabled=true`。`rewardWords` 现在按配置中的 `rewardWordMaximumLength` 校验，9-12 字母合法奖励词不会再被硬编码 8 字符过滤掉。JSON 写入会检查实际写入字节数和 flush 结果，写出失败返回非成功码。
- 补充自动化测试：`space_model_test` 覆盖奖励词校验、本地 Wordbank fallback、领域归一化和提示词领域名、奖励/敌机输入仲裁、奖励词移动与满血恢复、真实 `typegame space --test` CLI 分发、无效 JSON、缺少 letters、不兼容 settings、输出路径不可写，以及 9 字母奖励词被 CLI 使用。`space_view_test` 覆盖 Reward Domain 设置项应用。
- 新增 Space CLI 示例配置：`config/space_test_config.example.json` 提供固定 letters、本地 rewardWords、Space settings、scene、时长、tick 和三类测试轮次，可直接用于手动执行命令行测试并生成示例输出。
- 阶段性验证通过：VS2019 x64 Release 下 `space_model_test` 构建通过；`ctest --test-dir build\vs2019-x64 -C Release -R space_model_test --output-on-failure` 通过；当时完整 `ctest --test-dir build\vs2019-x64 -C Release --output-on-failure` 的 3 个测试全部通过；手动执行 `build\vs2019-x64\Release\typegame.exe space --test --input config\space_test_config.example.json --output build\vs2019-x64\space_test_output.json` 输出 `3/3 passed` 且 `networkEnabled: false`。

## 2026-05 No.3 - Space Polish And Shared Core Refinement

已完成项：

- 合并 Apple 与 Space 的字母公平随机机制：删除重复的 `AppleLetterDeck` 与 `SpaceLetterDeck`，新增共享 `LetterDeck` 到 `src/common/core/`。该牌堆内部维护 A-Z 队列，每次从队列前 5 个可用字母中按随机值选择一个，取出后放到队尾；Apple 和 Space 控制器均复用该实现，保持短期字母分布公平、O(26) 稳定开销和单一维护点。
- 强化 Space 可见字母不重复规则：模型的可用字母计算会排除所有仍在屏幕中的可见敌人字母，包括正在爆炸动画中的敌人；`spawnEnemy()` 仍会再次校验字母合法性和可见唯一性，避免刚被击中但爆炸尚未结束的敌人与新出生敌人出现相同字母。
- 调整普通敌机出生点范围：普通敌机不再从中心区域随机出生，而是在左/右两侧出生带中随机选择位置；生成后初始横向速度指向屏幕中心，让敌机更自然地切入中心摆动轨迹。陨石仍保持普通有效 X 范围生成和慢速竖直下落。
- 重写普通敌机中心轴摆动参数逻辑：敌机运动继续围绕屏幕中心线做平滑振荡，但横向回拉加速度改为由 `horizontalSpeedCap^2 / centerRange` 推导，并叠加小阻尼。这样不同难度下的波幅基本由 `centerRange` 固定，难度主要改变沿波运动速度和摆动周期，而不是让低难度横向摆幅过小或高难度横向失控。
- 保留并验证固定步长推进保护：`SpaceModel::advance()` 继续把较大的 elapsed 拆分为最大 0.05 秒的小步积分。中心轴摆动、子弹追尾、碰撞和爆炸生命周期都在小步内推进，避免暂停恢复或测试大步长导致敌机一次跳出预期轨迹。
- 增强自机子弹追尾能力：子弹仍不是瞬间锁定目标，而是通过转向加速度逐步把速度方向转向目标；在此基础上提高默认速度、基础转向加速度和按当前速度等级增长的转向加成。高难度下高速横漂敌机也能被诱导子弹稳定追上，减少敌机漂移甩脱子弹的情况。
- 实现 Space 高分榜功能：生命归零进入 GameOver 后，若分数非负且能进入前 9 名，会弹出名字输入框；确认后写入榜单，取消则不记录。若用户确认但不输入名字或只输入空白，则统一记录为 `anonymous`。
- 实现本地高分榜持久化：高分榜通过 `SpaceHighScoreBoard` 管理，按分数降序排序并只保留前 9 条；记录以 JSON 写入 `QStandardPaths::AppDataLocation` 下的 `space_high_scores.json`，保存使用 `QSaveFile`，打开高分榜和构造视图时都会重新加载，因此下次启动程序仍能查看历史记录。
- 实现 Space 高分榜页面：标题页和暂停页的 High Score 按钮进入榜单页，榜单页使用 `SPACE_HISCORE_BG.png` 参考背景并复用 Space Return 状态条按钮返回；记录文本按资源背景的表格行重新对齐，避免名字和分数贴到底部边框。
- 完善高分榜翻译与 UI 文本：高分录入标题、输入提示、空榜提示和 `anonymous` 默认名均走 Qt `tr()` 和 `translations/typegame_zh_CN.ts`，没有新增硬编码中文字符串。
- 补充 Space 相关测试：`space_model_test` 新增共享 `LetterDeck` 公平轮转测试、爆炸敌人字母保留测试、高分榜 top 9/本地路径/空名 anonymous/保存加载测试、低高速度摆幅一致测试，以及高速横漂敌机仍可被子弹命中的测试。
- 补充 Space 视图级测试：`space_view_test` 覆盖普通敌机从左右侧带出生，以及 High Score 页面显示和 Return 返回流程。
- 阶段性验证通过：`typegame`、`apple_model_test`、`space_model_test`、`space_view_test` 可在 VS2019 x64 Release 配置下构建；`ctest --test-dir .\build\vs2019-x64 -C Release --output-on-failure` 当时相关 3 个测试全部通过。

## 2026-05 No.2 - P0 Space Core Completion

已完成项：

- 完成 Space 本体核心 MVC 闭环：`SpaceModel` 负责敌机、子弹、自机、得分、生命、难度和状态；`SpaceController` 负责 QTimer 帧推进、敌机生成、暂停/恢复/重开和输入转发；`SpaceView` 负责标题页、战斗绘制、HUD、暂停菜单、GameOver 和设置弹窗。
- 实现 Space 生命周期状态机：支持 `Initial`、`Playing`、`Paused`、`End`。标题页 Start 进入 Playing，游戏中 ESC 进入 Paused，暂停页 Return 恢复本局，暂停页 Exit 返回 Space 标题页；生命归零进入 End 并显示 GameOver，按任意键返回 Space 标题页；只有 Space 标题页的 Exit/ESC 返回外层游戏主界面。
- 实现 Space 标题页和暂停页参考稿流程：标题页使用 `SPACE_MAINMENU_BG.png`，菜单按钮使用 `SPACE_START.png`、`SPACE_HISCORE.png`、`SPACE_OPTION.png`、`SPACE_EXIT.png` 等 Space 资源；暂停页按 `space-pause.png` 参考显示 Return、High Score、Option、Exit，其中 Exit 返回 Space 标题页。
- 实现 Space 设置弹窗：支持最大敌机数量 1-10、敌机速度等级 1-10、升级间隔 5-120 秒、奖励模式开关；三个数值项使用滑块和数字框双向同步；默认值为敌机数量 3、速度等级 3、奖励模式开启。
- 实现 Space 设置变更确认逻辑：标题页修改设置立即生效；若在游戏中或暂停页修改设置，会弹窗询问是否立即重开。选择 Yes 会应用新设置并从 0 分、满生命、初始难度重新开始；选择 Cancel 则当前局继续使用旧设置，新设置保存为 pending，并在下一次 Start 时生效。
- 实现敌机生成与可见字母唯一：敌机从屏幕上方生成，使用有效 X 范围；模型通过 `availableLetters()` 排除当前 Active 敌机字母，`spawnEnemy()` 再次校验字母合法性和唯一性，避免同屏敌机共享同一个字母。
- 实现敌机类型与运动：普通敌机和陨石可共存。陨石使用慢速匀速竖直下落；普通敌机围绕屏幕中心线做平滑摆动，运动逻辑是根据敌机中心点相对屏幕中心线的归一化偏移产生回拉加速度，同时叠加速度阻尼并限制横向速度上限，使其不触碰屏幕边缘，也不依赖软边界反弹。
- 实现大步长稳定性保护：`SpaceModel::advance()` 会把外部传入的 elapsed 拆分为最大 0.05 秒的小步推进。这样即使暂停恢复、调试 runner 或测试传入较大 elapsed，也不会让中心摆动运动一次积分跳出预期轨迹，子弹、敌机、自机和碰撞逻辑仍按稳定小步更新。
- 实现自机自动移动：玩家飞船固定在底部附近，自动左右匀速移动，碰到屏幕左右边界后反向，不接受玩家方向控制。
- 实现键盘匹配与战斗闭环：按下敌机对应字母时发射子弹；重复按同一目标不会无限堆叠子弹；按错字母会扣分；非游戏状态下输入不会改变模型。
- 实现诱导子弹：子弹从自机位置发射，初始朝向目标；每帧通过转向加速度逐步逼近目标方向，而不是瞬间锁定目标方向。子弹速度和转向加速度会随当前速度等级提升，高难度下仍能击中高速敌机。
- 实现命中、爆炸和得分：子弹命中敌机后敌机进入 Exploding 状态，播放爆炸帧动画；爆炸生命周期结束后移除敌机并按当前难度结算得分。正确击毁的基础分和难度奖励保存在 `SpaceSettings` 中。
- 实现生命和碰撞：生命初始值为 18；敌机与自机发生碰撞时扣 1 点生命并进入爆炸，敌机落底离开屏幕后同样扣 1 点生命；生命降为 0 后清空敌机和子弹并进入 GameOver。
- 实现 HUD：战斗中左上角显示得分，顶部中间显示生命，右上角显示当前有效速度等级和升级倒计时。
- 实现难度升级：倒计时归零且玩家仍存活时提升难度并重置倒计时；升级会增加敌机纵向速度、普通敌机横向速度上限和横向加速度，同时保持中心摆动范围基本稳定，避免高难度下横向运动失控。
- 实现 Space 资源裁剪：敌机、自机、陨石素材按精灵图处理。敌机和自机使用三列四行、11 个有效帧循环，跳过右下角空帧；陨石使用三列四行、12 帧循环；菜单按钮按三态横向 strip 裁剪，避免直接绘制整张状态图。
- 实现 GameOver 显示：生命耗尽后先进入 GameOver 画面，显示 `GameOver` 和返回标题提示；任意键返回 Space 标题页，不直接跳回外层游戏主界面。
- 完善翻译和资源使用：新增 Space 相关 UI 文本翻译，继续使用 `tr()` 和 `translations/typegame_zh_CN.ts`；图片资源通过 `ResourceService` 的 qrc alias 获取，不在运行时代码中硬编码资源文件系统路径。
- 补充 Space 单元测试：`space_model_test` 覆盖设置归一化、状态切换、敌机字母唯一、普通敌机中心摆动、陨石匀速下落、自机边界反向、按错扣分、子弹发射、延迟爆炸计分、子弹渐进转向、碰撞扣生命/GameOver、升级倒计时、升级后速度组件增加、敌机离屏扣生命不扣分，以及大 elapsed 下中心摆动仍在稳定范围内。
- 补充 Space 视图级测试：`space_view_test` 覆盖游戏中 ESC 进入暂停页、暂停 Return 恢复、暂停 Exit 返回 Space 标题、标题 ESC 返回外层、GameOver 任意键返回标题，以及暂停页设置变更时 Yes 立即重开、Cancel 保存到下一局生效。
- 阶段性验证通过：`typegame`、`space_model_test`、`space_view_test` 可在 VS2019 x64 Release 配置下构建；`ctest --test-dir .\build\vs2019-x64 -C Release --output-on-failure` 当时相关 3 个测试全部通过。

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
- 实现成功/失败统计和准确率：当前最终口径为 `accuracy = correctInputs / totalInputs * 100%`，无有效输入时返回 0；失败数只表示苹果掉落次数，不参与准确率分母。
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
- CMake 使用 Qt5；最终上传前已改为通过环境变量或 Qt5 `qmake`
  解析 Qt5 路径，不再提交本机绝对路径。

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
