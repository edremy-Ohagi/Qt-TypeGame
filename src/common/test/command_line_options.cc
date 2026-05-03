#include "common/test/command_line_options.h"

namespace typegame {

CommandLineOptions CommandLineOptionsParser::parse(const QStringList &arguments) const
{
	CommandLineOptions options;
	if (arguments.size() <= 1)
	{
		return options;
	}

	options.gameName = arguments.at(1).trimmed().toLower();
	for (int index = 2; index < arguments.size(); ++index)
	{
		const QString argument = arguments.at(index);
		if (argument == QStringLiteral("--test"))
		{
			options.isTestMode = true;
		}
		else if (argument == QStringLiteral("--input"))
		{
			if (index + 1 >= arguments.size())
			{
				options.error = QStringLiteral("Missing value after --input.");
				return options;
			}
			options.inputFilePath = arguments.at(++index);
		}
		else if (argument == QStringLiteral("--output"))
		{
			if (index + 1 >= arguments.size())
			{
				options.error = QStringLiteral("Missing value after --output.");
				return options;
			}
			options.outputFilePath = arguments.at(++index);
		}
		else
		{
			options.error = QStringLiteral("Unknown argument: %1").arg(argument);
			return options;
		}
	}

	if (!options.isTestMode)
	{
		return options;
	}

	if (options.gameName.isEmpty())
	{
		options.error = QStringLiteral("Missing game name.");
	}
	else if (options.inputFilePath.isEmpty())
	{
		options.error = QStringLiteral("Missing --input <config_file>.");
	}
	else if (options.outputFilePath.isEmpty())
	{
		options.error = QStringLiteral("Missing --output <result_file>.");
	}

	return options;
}

} // namespace typegame
