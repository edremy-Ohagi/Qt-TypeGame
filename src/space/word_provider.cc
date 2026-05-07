#include "space/word_provider.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>
#include <QUrl>
#include <QtGlobal>

namespace typegame {
namespace {

constexpr int gs_minimumRewardWordLength = 3;
constexpr int gs_minimumRewardWordMaximumLength = 3;
constexpr int gs_maximumRewardWordMaximumLength = 12;
constexpr int gs_minimumTimeoutMilliseconds = 1000;
constexpr int gs_maximumTimeoutMilliseconds = 10000;
constexpr int gs_minimumMaxTokens = 4;
constexpr int gs_maximumMaxTokens = 64;
constexpr const char *gs_allWordsDomain = "all";
constexpr const char *gs_randomDomain = "random";

QString EnvironmentValue(const char *pName)
{
	return QString::fromLocal8Bit(qgetenv(pName)).trimmed();
}

QStringList ConcreteRewardDomainIds()
{
	return QStringList()
		<< QStringLiteral("finance")
		<< QStringLiteral("medicine")
		<< QStringLiteral("science")
		<< QStringLiteral("technology")
		<< QStringLiteral("travel")
		<< QStringLiteral("culture")
		<< QStringLiteral("history")
		<< QStringLiteral("food")
		<< QStringLiteral("environment")
		<< QStringLiteral("art");
}

bool IsCommonStopWord(const QString &word)
{
	static const QStringList s_stopWords = QStringList()
		<< QStringLiteral("THE")
		<< QStringLiteral("AND")
		<< QStringLiteral("FOR")
		<< QStringLiteral("ARE")
		<< QStringLiteral("BUT")
		<< QStringLiteral("NOT")
		<< QStringLiteral("YOU")
		<< QStringLiteral("YOUR")
		<< QStringLiteral("THAT")
		<< QStringLiteral("THIS")
		<< QStringLiteral("WITH")
		<< QStringLiteral("FROM")
		<< QStringLiteral("HAVE")
		<< QStringLiteral("WILL")
		<< QStringLiteral("WERE")
		<< QStringLiteral("WAS")
		<< QStringLiteral("HAS")
		<< QStringLiteral("HAD")
		<< QStringLiteral("CAN")
		<< QStringLiteral("ITS")
		<< QStringLiteral("THEIR")
		<< QStringLiteral("THESE")
		<< QStringLiteral("THOSE")
		<< QStringLiteral("THERE")
		<< QStringLiteral("WHEN")
		<< QStringLiteral("WHERE")
		<< QStringLiteral("WHICH")
		<< QStringLiteral("ABOUT")
		<< QStringLiteral("INTO")
		<< QStringLiteral("MORE")
		<< QStringLiteral("MOST")
		<< QStringLiteral("SOME");
	return s_stopWords.contains(word);
}

void AppendUniqueWord(QHash<QString, QStringList> *pWordsByDomain, const QString &domain, const QString &word)
{
	if (pWordsByDomain == nullptr || domain.isEmpty() || word.isEmpty())
	{
		return;
	}

	QStringList words = pWordsByDomain->value(domain);
	if (!words.contains(word))
	{
		words.append(word);
		pWordsByDomain->insert(domain, words);
	}
}

QStringList DomainsForArticle(const QString &fileName)
{
	const QString lowerName = fileName.toLower();
	QStringList domains;
	auto addDomain = [&domains](const QString &domain)
	{
		if (!domains.contains(domain))
		{
			domains.append(domain);
		}
	};

	if (lowerName.contains(QStringLiteral("econom"))
		|| lowerName.contains(QStringLiteral("dollar"))
		|| lowerName.contains(QStringLiteral("census")))
	{
		addDomain(QStringLiteral("finance"));
	}
	if (lowerName.contains(QStringLiteral("medica"))
		|| lowerName.contains(QStringLiteral("medicine"))
		|| lowerName.contains(QStringLiteral("hygiene"))
		|| lowerName.contains(QStringLiteral("contact lenses")))
	{
		addDomain(QStringLiteral("medicine"));
	}
	if (lowerName.contains(QStringLiteral("scientific"))
		|| lowerName.contains(QStringLiteral("science"))
		|| lowerName.contains(QStringLiteral("edison")))
	{
		addDomain(QStringLiteral("science"));
	}
	if (lowerName.contains(QStringLiteral("technology"))
		|| lowerName.contains(QStringLiteral("e-mail"))
		|| lowerName.contains(QStringLiteral("email")))
	{
		addDomain(QStringLiteral("technology"));
	}
	if (lowerName.contains(QStringLiteral("travel"))
		|| lowerName.contains(QStringLiteral("city"))
		|| lowerName.contains(QStringLiteral("shan"))
		|| lowerName.contains(QStringLiteral("davao"))
		|| lowerName.contains(QStringLiteral("canyon"))
		|| lowerName.contains(QStringLiteral("yarmouth"))
		|| lowerName.contains(QStringLiteral("songyuan"))
		|| lowerName.contains(QStringLiteral("jilin")))
	{
		addDomain(QStringLiteral("travel"));
	}
	if (lowerName.contains(QStringLiteral("culture"))
		|| lowerName.contains(QStringLiteral("festival"))
		|| lowerName.contains(QStringLiteral("christmas"))
		|| lowerName.contains(QStringLiteral("halloween"))
		|| lowerName.contains(QStringLiteral("thanksgiving"))
		|| lowerName.contains(QStringLiteral("stockings"))
		|| lowerName.contains(QStringLiteral("customs"))
		|| lowerName.contains(QStringLiteral("swords")))
	{
		addDomain(QStringLiteral("culture"));
	}
	if (lowerName.contains(QStringLiteral("history"))
		|| lowerName.contains(QStringLiteral("origin"))
		|| lowerName.contains(QStringLiteral("death")))
	{
		addDomain(QStringLiteral("history"));
	}
	if (lowerName.contains(QStringLiteral("food"))
		|| lowerName.contains(QStringLiteral("cooking"))
		|| lowerName.contains(QStringLiteral("lunch")))
	{
		addDomain(QStringLiteral("food"));
	}
	if (lowerName.contains(QStringLiteral("rubbish"))
		|| lowerName.contains(QStringLiteral("globalization")))
	{
		addDomain(QStringLiteral("environment"));
	}
	if (lowerName.contains(QStringLiteral("art"))
		|| lowerName.contains(QStringLiteral("film"))
		|| lowerName.contains(QStringLiteral("oscar"))
		|| lowerName.contains(QStringLiteral("books"))
		|| lowerName.contains(QStringLiteral("romantic"))
		|| lowerName.contains(QStringLiteral("fairy"))
		|| lowerName.contains(QStringLiteral("dream")))
	{
		addDomain(QStringLiteral("art"));
	}

	if (domains.isEmpty())
	{
		domains.append(QStringLiteral("culture"));
	}

	return domains;
}

QHash<QString, QStringList> LoadWordbankWords()
{
	QHash<QString, QStringList> wordsByDomain;
	QDir wordbankDir(QStringLiteral(":/wordbank"));
	const QStringList fileNames = wordbankDir.entryList(QStringList() << QStringLiteral("*.txt"),
		QDir::Files, QDir::Name);
	static const QRegularExpression s_tokenExpression(QStringLiteral("[A-Za-z]+"));

	for (const QString &fileName : fileNames)
	{
		QFile file(wordbankDir.filePath(fileName));
		if (!file.open(QIODevice::ReadOnly))
		{
			continue;
		}

		const QString text = QString::fromUtf8(file.readAll());
		const QStringList domains = DomainsForArticle(fileName);
		QRegularExpressionMatchIterator iterator = s_tokenExpression.globalMatch(text);
		while (iterator.hasNext())
		{
			const QString word = NormalizeRewardWord(iterator.next().captured(0), gs_maximumRewardWordMaximumLength);
			if (word.isEmpty() || IsCommonStopWord(word))
			{
				continue;
			}

			AppendUniqueWord(&wordsByDomain, QString::fromLatin1(gs_allWordsDomain), word);
			for (const QString &domain : domains)
			{
				AppendUniqueWord(&wordsByDomain, domain, word);
			}
		}
	}

	return wordsByDomain;
}

QStringList NormalizedExcludedWords(const QStringList &words, int maximumLength)
{
	QStringList normalizedWords;
	for (const QString &word : words)
	{
		const QString normalizedWord = NormalizeRewardWord(word, maximumLength);
		if (!normalizedWord.isEmpty() && !normalizedWords.contains(normalizedWord))
		{
			normalizedWords.append(normalizedWord);
		}
	}

	return normalizedWords;
}

bool IsGenericResponseToken(const QString &word)
{
	static const QStringList s_genericTokens = QStringList()
		<< QStringLiteral("WORD")
		<< QStringLiteral("ANSWER")
		<< QStringLiteral("OUTPUT")
		<< QStringLiteral("RESULT")
		<< QStringLiteral("RETURN")
		<< QStringLiteral("RESPONSE")
		<< QStringLiteral("FINAL")
		<< QStringLiteral("HERE")
		<< QStringLiteral("SINGLE")
		<< QStringLiteral("LOWERCASE")
		<< QStringLiteral("UPPERCASE")
		<< QStringLiteral("THINK")
		<< QStringLiteral("THINKING");
	return s_genericTokens.contains(word);
}

QString CleanRewardReplyText(QString text)
{
	static const QRegularExpression s_thinkBlockExpression(QStringLiteral("<think\\b[^>]*>.*?</think>"),
		QRegularExpression::DotMatchesEverythingOption | QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression s_markupExpression(QStringLiteral("<[^>]*>"));
	static const QRegularExpression s_separatorExpression(QStringLiteral("[`\"'\\[\\]\\(\\)\\{\\}:;,.!?/\\\\|=_+\\-]+"));

	text.replace(s_thinkBlockExpression, QStringLiteral(" "));
	text.replace(s_markupExpression, QStringLiteral(" "));
	text.replace(s_separatorExpression, QStringLiteral(" "));
	text.replace(QChar(0x201C), QChar(' '));
	text.replace(QChar(0x201D), QChar(' '));
	text.replace(QChar(0x2018), QChar(' '));
	text.replace(QChar(0x2019), QChar(' '));
	text.replace(QChar(0xFF1A), QChar(' '));
	return text;
}

QString JsonStringValue(const QJsonObject &object, const QString &camelName, const QString &snakeName)
{
	const QString camelValue = object.value(camelName).toString().trimmed();
	if (!camelValue.isEmpty())
	{
		return camelValue;
	}

	return object.value(snakeName).toString().trimmed();
}

void ApplyConfigObject(const QJsonObject &object, SiliconFlowConfig *pConfig)
{
	if (pConfig == nullptr)
	{
		return;
	}

	if (object.contains(QStringLiteral("enabled")))
	{
		pConfig->enabled = object.value(QStringLiteral("enabled")).toBool(pConfig->enabled);
	}

	const QString provider = object.value(QStringLiteral("provider")).toString().trimmed();
	if (!provider.isEmpty())
	{
		pConfig->provider = provider;
	}

	const QString endpoint = object.value(QStringLiteral("endpoint")).toString().trimmed();
	if (!endpoint.isEmpty())
	{
		pConfig->endpoint = endpoint;
	}

	const QString model = object.value(QStringLiteral("model")).toString().trimmed();
	if (!model.isEmpty())
	{
		pConfig->model = model;
	}

	const QString apiKey = JsonStringValue(object, QStringLiteral("apiKey"), QStringLiteral("api_key"));
	if (!apiKey.isEmpty())
	{
		pConfig->apiKey = apiKey;
	}

	if (object.contains(QStringLiteral("timeoutMilliseconds")))
	{
		pConfig->timeoutMilliseconds = object.value(QStringLiteral("timeoutMilliseconds")).toInt(
			pConfig->timeoutMilliseconds);
	}
	else if (object.contains(QStringLiteral("timeout_ms")))
	{
		pConfig->timeoutMilliseconds = object.value(QStringLiteral("timeout_ms")).toInt(
			pConfig->timeoutMilliseconds);
	}

	if (object.contains(QStringLiteral("maximumWordLength")))
	{
		pConfig->maximumWordLength = object.value(QStringLiteral("maximumWordLength")).toInt(
			pConfig->maximumWordLength);
	}
	else if (object.contains(QStringLiteral("max_word_length")))
	{
		pConfig->maximumWordLength = object.value(QStringLiteral("max_word_length")).toInt(
			pConfig->maximumWordLength);
	}

	if (object.contains(QStringLiteral("maxTokens")))
	{
		pConfig->maxTokens = object.value(QStringLiteral("maxTokens")).toInt(pConfig->maxTokens);
	}
	else if (object.contains(QStringLiteral("max_tokens")))
	{
		pConfig->maxTokens = object.value(QStringLiteral("max_tokens")).toInt(pConfig->maxTokens);
	}

	if (object.contains(QStringLiteral("temperature")))
	{
		pConfig->temperature = object.value(QStringLiteral("temperature")).toDouble(pConfig->temperature);
	}

	if (object.contains(QStringLiteral("topP")))
	{
		pConfig->topP = object.value(QStringLiteral("topP")).toDouble(pConfig->topP);
	}
	else if (object.contains(QStringLiteral("top_p")))
	{
		pConfig->topP = object.value(QStringLiteral("top_p")).toDouble(pConfig->topP);
	}

	if (object.contains(QStringLiteral("enableThinking")))
	{
		pConfig->enableThinking = object.value(QStringLiteral("enableThinking")).toBool(pConfig->enableThinking);
	}
	else if (object.contains(QStringLiteral("enable_thinking")))
	{
		pConfig->enableThinking = object.value(QStringLiteral("enable_thinking")).toBool(pConfig->enableThinking);
	}

	QJsonArray fallbackModels = object.value(QStringLiteral("fallbackModels")).toArray();
	if (fallbackModels.isEmpty())
	{
		fallbackModels = object.value(QStringLiteral("fallback_models")).toArray();
	}
	if (!fallbackModels.isEmpty())
	{
		pConfig->fallbackModels.clear();
		for (const QJsonValue &value : fallbackModels)
		{
			const QString fallbackModel = value.toString().trimmed();
			if (!fallbackModel.isEmpty() && !pConfig->fallbackModels.contains(fallbackModel))
			{
				pConfig->fallbackModels.append(fallbackModel);
			}
		}
	}
}

bool LoadConfigFile(const QString &filePath, SiliconFlowConfig *pConfig)
{
	if (filePath.trimmed().isEmpty() || pConfig == nullptr)
	{
		return false;
	}

	QFile file(filePath);
	if (!file.exists() || !file.open(QIODevice::ReadOnly))
	{
		return false;
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject())
	{
		return false;
	}

	ApplyConfigObject(document.object(), pConfig);
	return true;
}

QStringList ConfigPathCandidates()
{
	QStringList paths;
	const QString environmentPath = EnvironmentValue("TYPEGAME_LLM_CONFIG");
	if (!environmentPath.isEmpty())
	{
		paths.append(environmentPath);
	}

	const QString applicationDirPath = QCoreApplication::applicationDirPath();
	if (!applicationDirPath.isEmpty())
	{
		const QStringList relativeConfigDirs = QStringList()
			<< QStringLiteral("config")
			<< QDir(QStringLiteral("..")).filePath(QStringLiteral("config"))
			<< QDir(QDir(QStringLiteral("..")).filePath(QStringLiteral(".."))).filePath(QStringLiteral("config"))
			<< QDir(QDir(QDir(QStringLiteral("..")).filePath(QStringLiteral(".."))).filePath(
				QStringLiteral(".."))).filePath(QStringLiteral("config"));
		for (const QString &relativeConfigDir : relativeConfigDirs)
		{
			const QDir configDir(QDir(applicationDirPath).filePath(relativeConfigDir));
			paths.append(configDir.filePath(QStringLiteral("llm_config.json")));
			paths.append(configDir.filePath(QStringLiteral("llm-config.json")));
		}
	}

	const QDir currentConfigDir(QDir::current().filePath(QStringLiteral("config")));
	paths.append(currentConfigDir.filePath(QStringLiteral("llm_config.json")));
	paths.append(currentConfigDir.filePath(QStringLiteral("llm-config.json")));
	paths.removeDuplicates();
	return paths;
}

QByteArray BuildRequestBody(const SiliconFlowConfig &config, const WordProviderRequest &request,
	const QString &model)
{
	QJsonArray messages;
	const QStringList excludedWords = NormalizedExcludedWords(request.excludedWords, request.maximumLength);
	QString prompt = QStringLiteral("Return one common lowercase English word about %1. "
		"Rules: output exactly one word; match regex ^[a-z]{3,%2}$; "
		"no punctuation; no explanation; avoid proper nouns and hyphenated words.")
		.arg(RewardDomainPromptName(request.domain))
		.arg(request.maximumLength);
	if (!excludedWords.isEmpty())
	{
		QStringList lowercaseExcludedWords;
		for (int index = 0; index < excludedWords.size() && index < 16; ++index)
		{
			lowercaseExcludedWords.append(excludedWords.at(index).toLower());
		}
		prompt.append(QStringLiteral(" Do not return any of these recently used words: %1.")
			.arg(lowercaseExcludedWords.join(QStringLiteral(", "))));
	}

	QJsonObject userMessage;
	userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
	userMessage.insert(QStringLiteral("content"), prompt);
	messages.append(userMessage);

	QJsonObject root;
	root.insert(QStringLiteral("model"), model);
	root.insert(QStringLiteral("messages"), messages);
	root.insert(QStringLiteral("max_tokens"), config.maxTokens);
	root.insert(QStringLiteral("temperature"), config.temperature);
	root.insert(QStringLiteral("top_p"), config.topP);
	root.insert(QStringLiteral("enable_thinking"), config.enableThinking);
	root.insert(QStringLiteral("stream"), false);
	return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QString WordFromReplyBody(const QByteArray &body, int maximumLength)
{
	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isObject())
	{
		return QString();
	}

	const QJsonArray choices = document.object().value(QStringLiteral("choices")).toArray();
	if (choices.isEmpty())
	{
		return QString();
	}

	const QJsonObject firstChoice = choices.first().toObject();
	const QJsonObject message = firstChoice.value(QStringLiteral("message")).toObject();
	QString content = message.value(QStringLiteral("content")).toString();
	if (content.trimmed().isEmpty())
	{
		content = firstChoice.value(QStringLiteral("text")).toString();
	}

	return ExtractRewardWord(content, maximumLength);
}

} // namespace

SiliconFlowConfig SiliconFlowConfig::defaults()
{
	return SiliconFlowConfig();
}

SiliconFlowConfig SiliconFlowConfig::fromDefaultLocations()
{
	SiliconFlowConfig config = SiliconFlowConfig::defaults();
	for (const QString &path : ConfigPathCandidates())
	{
		LoadConfigFile(path, &config);
	}

	const QString apiKey = EnvironmentValue("TYPEGAME_SILICONFLOW_API_KEY");
	if (!apiKey.isEmpty())
	{
		config.apiKey = apiKey;
	}

	config.normalize();
	return config;
}

void SiliconFlowConfig::normalize()
{
	endpoint = endpoint.trimmed();
	if (endpoint.isEmpty())
	{
		endpoint = QStringLiteral("https://api.siliconflow.cn/v1/chat/completions");
	}

	model = model.trimmed();
	if (model.isEmpty())
	{
		model = QStringLiteral("THUDM/GLM-4-9B-0414");
	}
	QStringList normalizedFallbackModels;
	for (const QString &fallbackModel : fallbackModels)
	{
		const QString normalizedFallbackModel = fallbackModel.trimmed();
		if (!normalizedFallbackModel.isEmpty() && normalizedFallbackModel != model
			&& !normalizedFallbackModels.contains(normalizedFallbackModel))
		{
			normalizedFallbackModels.append(normalizedFallbackModel);
		}
	}
	fallbackModels = normalizedFallbackModels;

	apiKey = apiKey.trimmed();
	provider = provider.trimmed().toLower();
	if (provider.isEmpty())
	{
		provider = QStringLiteral("siliconflow");
	}
	timeoutMilliseconds = qBound(gs_minimumTimeoutMilliseconds, timeoutMilliseconds, gs_maximumTimeoutMilliseconds);
	maximumWordLength = qBound(gs_minimumRewardWordMaximumLength, maximumWordLength,
		gs_maximumRewardWordMaximumLength);
	maxTokens = qBound(gs_minimumMaxTokens, maxTokens, gs_maximumMaxTokens);
	temperature = qBound(0.0, temperature, 2.0);
	topP = qBound(0.01, topP, 1.0);
}

bool SiliconFlowConfig::hasApiKey() const
{
	return enabled && provider == QStringLiteral("siliconflow") && !apiKey.trimmed().isEmpty();
}

QString NormalizeRewardWord(const QString &word, int maximumLength)
{
	const int boundedMaximumLength = qBound(gs_minimumRewardWordMaximumLength, maximumLength,
		gs_maximumRewardWordMaximumLength);
	const QString trimmedWord = word.trimmed();
	if (trimmedWord.size() < gs_minimumRewardWordLength || trimmedWord.size() > boundedMaximumLength)
	{
		return QString();
	}

	static const QRegularExpression s_wordExpression(QStringLiteral("^[A-Za-z]+$"));
	if (!s_wordExpression.match(trimmedWord).hasMatch())
	{
		return QString();
	}

	return trimmedWord.toUpper();
}

QString ExtractRewardWord(const QString &text, int maximumLength)
{
	const int boundedMaximumLength = qBound(gs_minimumRewardWordMaximumLength, maximumLength,
		gs_maximumRewardWordMaximumLength);
	static const QRegularExpression s_tokenExpression(QStringLiteral("[A-Za-z]+"));
	QStringList candidates;
	QRegularExpressionMatchIterator iterator = s_tokenExpression.globalMatch(CleanRewardReplyText(text));
	while (iterator.hasNext())
	{
		const QString candidate = NormalizeRewardWord(iterator.next().captured(0), boundedMaximumLength);
		if (!candidate.isEmpty() && !IsCommonStopWord(candidate) && !IsGenericResponseToken(candidate))
		{
			candidates.append(candidate);
		}
	}

	return (candidates.size() == 1) ? candidates.first() : QString();
}

bool IsValidRewardWord(const QString &word, int maximumLength)
{
	return !NormalizeRewardWord(word, maximumLength).isEmpty();
}

QStringList RewardDomainIds(bool includeRandom)
{
	QStringList domains;
	if (includeRandom)
	{
		domains.append(QString::fromLatin1(gs_randomDomain));
	}
	domains.append(ConcreteRewardDomainIds());
	return domains;
}

QString NormalizeRewardDomain(const QString &domain)
{
	QString normalizedDomain = domain.trimmed().toLower();
	normalizedDomain.replace(QChar('-'), QChar('_'));
	normalizedDomain.replace(QChar(' '), QChar('_'));
	if (normalizedDomain == QStringLiteral("medical") || normalizedDomain == QStringLiteral("health"))
	{
		normalizedDomain = QStringLiteral("medicine");
	}
	else if (normalizedDomain == QStringLiteral("research"))
	{
		normalizedDomain = QStringLiteral("science");
	}
	else if (normalizedDomain == QStringLiteral("economy") || normalizedDomain == QStringLiteral("economic"))
	{
		normalizedDomain = QStringLiteral("finance");
	}
	else if (normalizedDomain == QStringLiteral("arts") || normalizedDomain == QStringLiteral("literature"))
	{
		normalizedDomain = QStringLiteral("art");
	}

	return RewardDomainIds(true).contains(normalizedDomain)
		? normalizedDomain
		: QString::fromLatin1(gs_randomDomain);
}

QString RewardDomainPromptName(const QString &domain)
{
	const QString normalizedDomain = NormalizeRewardDomain(domain);
	if (normalizedDomain == QStringLiteral("finance"))
	{
		return QStringLiteral("finance and economics");
	}
	if (normalizedDomain == QStringLiteral("medicine"))
	{
		return QStringLiteral("medicine and healthcare");
	}
	if (normalizedDomain == QStringLiteral("science"))
	{
		return QStringLiteral("scientific research");
	}
	if (normalizedDomain == QStringLiteral("technology"))
	{
		return QStringLiteral("technology");
	}
	if (normalizedDomain == QStringLiteral("travel"))
	{
		return QStringLiteral("travel and geography");
	}
	if (normalizedDomain == QStringLiteral("culture"))
	{
		return QStringLiteral("culture and customs");
	}
	if (normalizedDomain == QStringLiteral("history"))
	{
		return QStringLiteral("history");
	}
	if (normalizedDomain == QStringLiteral("food"))
	{
		return QStringLiteral("food and cooking");
	}
	if (normalizedDomain == QStringLiteral("environment"))
	{
		return QStringLiteral("environment");
	}
	if (normalizedDomain == QStringLiteral("art"))
	{
		return QStringLiteral("art and literature");
	}

	return QStringLiteral("general knowledge");
}

WordProvider::WordProvider(QObject *pParent)
	: QObject(pParent)
{
}

WordProvider::~WordProvider() = default;

LocalWordProvider::LocalWordProvider(QObject *pParent)
	: WordProvider(pParent)
	, m_wordsByDomain(LoadWordbankWords())
	, m_nextWordIndexes()
{
	if (m_wordsByDomain.value(QString::fromLatin1(gs_allWordsDomain)).isEmpty())
	{
		for (const QString &word : defaultWords())
		{
			AppendUniqueWord(&m_wordsByDomain, QString::fromLatin1(gs_allWordsDomain), word);
		}
	}
}

LocalWordProvider::LocalWordProvider(const QStringList &words, QObject *pParent)
	: WordProvider(pParent)
	, m_wordsByDomain()
	, m_nextWordIndexes()
{
	for (const QString &word : words)
	{
		const QString normalizedWord = NormalizeRewardWord(word, 8);
		if (!normalizedWord.isEmpty())
		{
			AppendUniqueWord(&m_wordsByDomain, QString::fromLatin1(gs_allWordsDomain), normalizedWord);
		}
	}

	if (m_wordsByDomain.value(QString::fromLatin1(gs_allWordsDomain)).isEmpty())
	{
		for (const QString &word : defaultWords())
		{
			AppendUniqueWord(&m_wordsByDomain, QString::fromLatin1(gs_allWordsDomain), word);
		}
	}
}

void LocalWordProvider::requestWord(const WordProviderRequest &request)
{
	const int maximumLength = qBound(gs_minimumRewardWordMaximumLength, request.maximumLength,
		gs_maximumRewardWordMaximumLength);
	const QStringList excludedWords = NormalizedExcludedWords(request.excludedWords, maximumLength);
	const QString requestedDomain = NormalizeRewardDomain(request.domain);
	const QString allWordsDomain = QString::fromLatin1(gs_allWordsDomain);
	const QString bucketDomain = requestedDomain != QString::fromLatin1(gs_randomDomain)
		&& !m_wordsByDomain.value(requestedDomain).isEmpty()
			? requestedDomain
			: allWordsDomain;
	const QStringList words = m_wordsByDomain.value(bucketDomain);
	QString selectedWord;

	if (words.isEmpty())
	{
		QTimer::singleShot(0, this, [this]()
		{
			emit wordFailed(QStringLiteral("local word list empty"));
		});
		return;
	}

	for (int offset = 0; offset < words.size(); ++offset)
	{
		const int index = (m_nextWordIndexes.value(bucketDomain, 0) + offset) % words.size();
		const QString candidate = NormalizeRewardWord(words.at(index), maximumLength);
		if (!candidate.isEmpty() && !excludedWords.contains(candidate))
		{
			selectedWord = candidate;
			m_nextWordIndexes.insert(bucketDomain, (index + 1) % words.size());
			break;
		}
	}

	if (selectedWord.isEmpty())
	{
		QTimer::singleShot(0, this, [this]()
		{
			emit wordFailed(QStringLiteral("local word list exhausted"));
		});
		return;
	}

	QTimer::singleShot(0, this, [this, selectedWord]()
	{
		emit wordReady(selectedWord);
	});
}

QStringList LocalWordProvider::defaultWords()
{
	return QStringList()
		<< QStringLiteral("ORBIT")
		<< QStringLiteral("LASER")
		<< QStringLiteral("NOVA")
		<< QStringLiteral("COMET")
		<< QStringLiteral("PILOT")
		<< QStringLiteral("ROCKET")
		<< QStringLiteral("ASTRO")
		<< QStringLiteral("DELTA")
		<< QStringLiteral("GALAXY")
		<< QStringLiteral("VECTOR")
		<< QStringLiteral("METEOR")
		<< QStringLiteral("BOOST")
		<< QStringLiteral("SHIELD")
		<< QStringLiteral("COSMIC")
		<< QStringLiteral("ION");
}

SiliconFlowWordProvider::SiliconFlowWordProvider(const SiliconFlowConfig &config, QObject *pParent)
	: WordProvider(pParent)
	, m_config(config)
	, m_pNetworkAccessManager(new QNetworkAccessManager(this))
	, m_pCurrentReply(nullptr)
	, m_pTimeoutTimer(new QTimer(this))
	, m_currentRequest()
	, m_pendingModels()
	, m_currentModel()
{
	m_config.normalize();
	m_pTimeoutTimer->setSingleShot(true);
	connect(m_pTimeoutTimer, &QTimer::timeout, this, [this]()
	{
		handleTimeout();
	});
}

SiliconFlowWordProvider::~SiliconFlowWordProvider()
{
	cancelCurrentRequest();
}

void SiliconFlowWordProvider::requestWord(const WordProviderRequest &request)
{
	cancelCurrentRequest();
	m_currentRequest = request;
	m_currentRequest.maximumLength = qBound(gs_minimumRewardWordMaximumLength,
		qMin(request.maximumLength, m_config.maximumWordLength), gs_maximumRewardWordMaximumLength);

	if (!isConfigured())
	{
		emitFailureLater(QStringLiteral("siliconflow api key missing"));
		return;
	}

	m_pendingModels.clear();
	m_pendingModels.append(m_config.model);
	for (const QString &fallbackModel : m_config.fallbackModels)
	{
		if (!m_pendingModels.contains(fallbackModel))
		{
			m_pendingModels.append(fallbackModel);
		}
	}
	requestNextModel();
}

bool SiliconFlowWordProvider::isConfigured() const
{
	return m_config.hasApiKey();
}

void SiliconFlowWordProvider::requestNextModel()
{
	if (m_pendingModels.isEmpty())
	{
		emit wordFailed(QStringLiteral("siliconflow model list empty"));
		return;
	}

	m_currentModel = m_pendingModels.takeFirst();
	QNetworkRequest networkRequest(QUrl(m_config.endpoint));
	networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
	networkRequest.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + m_config.apiKey.toUtf8());

	m_pCurrentReply = m_pNetworkAccessManager->post(networkRequest,
		BuildRequestBody(m_config, m_currentRequest, m_currentModel));
	QNetworkReply *pReply = m_pCurrentReply;
	m_pTimeoutTimer->start(m_config.timeoutMilliseconds);
	connect(pReply, &QNetworkReply::finished, this, [this, pReply]()
	{
		handleReplyFinished(pReply);
	});
}

void SiliconFlowWordProvider::cancelCurrentRequest()
{
	if (m_pCurrentReply == nullptr)
	{
		return;
	}

	QNetworkReply *pReply = m_pCurrentReply;
	m_pCurrentReply = nullptr;
	m_pTimeoutTimer->stop();
	m_pendingModels.clear();
	m_currentModel.clear();
	pReply->abort();
	pReply->deleteLater();
}

void SiliconFlowWordProvider::handleTimeout()
{
	if (m_pCurrentReply == nullptr)
	{
		return;
	}

	QNetworkReply *pReply = m_pCurrentReply;
	m_pCurrentReply = nullptr;
	pReply->abort();
	pReply->deleteLater();
	retryNextModelOrFail(QStringLiteral("siliconflow timeout"));
}

void SiliconFlowWordProvider::handleReplyFinished(QNetworkReply *pReply)
{
	if (pReply == nullptr)
	{
		return;
	}

	if (pReply != m_pCurrentReply)
	{
		pReply->deleteLater();
		return;
	}

	m_pTimeoutTimer->stop();
	m_pCurrentReply = nullptr;

	const QNetworkReply::NetworkError networkError = pReply->error();
	const QString networkErrorString = pReply->errorString();
	const int httpStatusCode = pReply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
	const QByteArray body = pReply->readAll();
	pReply->deleteLater();
	if (networkError != QNetworkReply::NoError)
	{
		retryNextModelOrFail(QStringLiteral("siliconflow network error status=%1: %2")
			.arg(httpStatusCode)
			.arg(networkErrorString));
		return;
	}

	const QString word = WordFromReplyBody(body, m_currentRequest.maximumLength);
	const QStringList excludedWords = NormalizedExcludedWords(m_currentRequest.excludedWords,
		m_currentRequest.maximumLength);
	if (word.isEmpty() || excludedWords.contains(word))
	{
		const QString responseBody = QString::fromUtf8(body.left(480)).simplified();
		retryNextModelOrFail(QStringLiteral("siliconflow invalid word max=%1 body=%2")
			.arg(m_currentRequest.maximumLength)
			.arg(responseBody));
		return;
	}

	emit wordReady(word);
}

void SiliconFlowWordProvider::retryNextModelOrFail(const QString &reason)
{
	if (!m_pendingModels.isEmpty())
	{
		requestNextModel();
		return;
	}

	emit wordFailed(reason);
}

void SiliconFlowWordProvider::emitFailureLater(const QString &reason)
{
	QTimer::singleShot(0, this, [this, reason]()
	{
		emit wordFailed(reason);
	});
}

} // namespace typegame
