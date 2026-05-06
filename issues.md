# 问题

## 已延期：GUI 目标使用控制台子系统

- 严重级别：P2
- 状态：按请求延期
- 来源：`CMakeLists.txt` 的代码评审发现

`typegame` 目前以控制台子系统可执行文件的方式构建，因此可以让
PowerShell 等待 `typegame.exe apple --test --input <json> --output <json>` 的执行，
并可靠地返回 stdout 和退出码。正常的 GUI 启动会在构造 `QApplication` 之前调用
`FreeConsole()`，但从 Explorer 启动时控制台窗口仍可能短暂闪现，而从终端启动正常
GUI 模式时会与父控制台分离。

后续可能的处理方式：将交付物拆分为一个 GUI 入口点和一个 CLI 测试入口点，或者保留
Windows 子系统的 GUI 目标，并增加一种更明确的测试模式控制台附加策略。
