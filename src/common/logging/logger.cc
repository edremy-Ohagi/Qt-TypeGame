#include "common/logging/logger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QStandardPaths>
#include <QTextStream>
#include <QtGlobal>

namespace typegame {
namespace {

QMutex *LoggerMutex()
{
	static QMutex s_mutex;
	return &s_mutex;
}

LoggerOutput &CurrentOutput()
{
	static LoggerOutput s_output = LoggerOutput::FileOnly;
	return s_output;
}

QString MessageTypeName(QtMsgType type)
{
	switch (type)
	{
	case QtDebugMsg:
		return QStringLiteral("DEBUG");
	case QtInfoMsg:
		return QStringLiteral("INFO");
	case QtWarningMsg:
		return QStringLiteral("WARN");
	case QtCriticalMsg:
		return QStringLiteral("ERROR");
	case QtFatalMsg:
		return QStringLiteral("FATAL");
	}

	return QStringLiteral("INFO");
}

void WriteConsole(QtMsgType type, const QString &line)
{
	QTextStream stream((type == QtWarningMsg || type == QtCriticalMsg || type == QtFatalMsg) ? stderr : stdout);
	stream << line << "\n";
	stream.flush();
}

void MessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
{
	const QString timeText = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
	QString line = QStringLiteral("%1 [%2] %3")
		.arg(timeText)
		.arg(MessageTypeName(type))
		.arg(message);
	if (context.file != nullptr && context.line > 0)
	{
		line.append(QStringLiteral(" (%1:%2)").arg(QString::fromLocal8Bit(context.file)).arg(context.line));
	}

	QMutexLocker locker(LoggerMutex());
	const QString filePath = Logger::logFilePath();
	QFile file(filePath);
	if (file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append))
	{
		QTextStream stream(&file);
		stream << line << "\n";
		stream.flush();
	}

	if (CurrentOutput() == LoggerOutput::FileAndConsole)
	{
		WriteConsole(type, line);
	}

	if (type == QtFatalMsg)
	{
		abort();
	}
}

} // namespace

void Logger::install(LoggerOutput output)
{
	CurrentOutput() = output;
	const QFileInfo fileInfo(logFilePath());
	QDir().mkpath(fileInfo.absolutePath());
	qInstallMessageHandler(MessageHandler);
}

void Logger::uninstall()
{
	qInstallMessageHandler(nullptr);
}

QString Logger::logFilePath()
{
	const QByteArray configuredPath = qgetenv("TYPEGAME_LOG_FILE");
	if (!configuredPath.isEmpty())
	{
		return QString::fromLocal8Bit(configuredPath);
	}

	QString basePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	if (basePath.isEmpty())
	{
		basePath = QDir(QDir::tempPath()).filePath(QStringLiteral("TypeGame"));
	}

	return QDir(basePath).filePath(QStringLiteral("typegame.log"));
}

} // namespace typegame
