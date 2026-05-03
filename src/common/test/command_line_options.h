/* -------------------------------------------------------------------------
//    文件名      ：    command_line_options.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    命令行测试模式选项解析器
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_COMMAND_LINE_OPTIONS_H__
#define __TYPEGAME_COMMAND_LINE_OPTIONS_H__

#include <QString>
#include <QStringList>

namespace typegame {

struct CommandLineOptions
{
	bool isTestMode = false;
	QString gameName;
	QString inputFilePath;
	QString outputFilePath;
	QString error;
};

class CommandLineOptionsParser
{
public:
	CommandLineOptionsParser() = default;
	~CommandLineOptionsParser() = default;

	CommandLineOptionsParser(const CommandLineOptionsParser &other) = delete;
	CommandLineOptionsParser &operator=(const CommandLineOptionsParser &other) = delete;

	CommandLineOptions parse(const QStringList &arguments) const;
};

} // namespace typegame

#endif // __TYPEGAME_COMMAND_LINE_OPTIONS_H__
