/* -------------------------------------------------------------------------
//    文件名      ：    logger.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    应用日志安装与路径管理服务
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_LOGGER_H__
#define __TYPEGAME_LOGGER_H__

#include <QString>

namespace typegame {

enum class LoggerOutput
{
	FileOnly,
	FileAndConsole
};

class Logger
{
public:
	Logger() = delete;

	static void install(LoggerOutput output);
	static void uninstall();
	static QString logFilePath();
};

} // namespace typegame

#endif // __TYPEGAME_LOGGER_H__
