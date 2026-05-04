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

const int gs_minimumRewardWordLength = 3;
const int gs_minimumRewardWordMaximumLength = 3;
const int gs_maximumRewardWordMaximumLength = 12;
const int gs_minimumTimeoutMilliseconds = 1000;
const int gs_maximumTimeoutMilliseconds = 10000;

QString EnvironmentValue(const char *pName)
{
	return QString::fromLocal8Bit(qgetenv(pName)).trimmed();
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
		paths.append(QDir(applicationDirPath).filePath(QStringLiteral("config/llm_config.json")));
	}

	paths.append(QDir::current().filePath(QStringLiteral("config/llm_config.json")));
	paths.removeDuplicates();
	return paths;
}

QByteArray BuildRequestBody(const SiliconFlowConfig &config, const WordProviderRequest &request)
{
	QJsonArray messages;

	QJsonObject systemMessage;
	systemMessage.insert(QStringLiteral("role"), QStringLiteral("system"));
	systemMessage.insert(QStringLiteral("content"),
		QStringLiteral("Return exactly one short English alphabetic word for a typing game. "
			"Do not include punctuation, explanations, markdown, or extra text."));
	messages.append(systemMessage);

	QJsonObject userMessage;
	userMessage.insert(QStringLiteral("role"), QStringLiteral("user"));
	userMessage.insert(QStringLiteral("content"),
		QStringLiteral("Generate one reward word with 3 to %1 letters.").arg(request.maximumLength));
	messages.append(userMessage);

	QJsonObject root;
	root.insert(QStringLiteral("model"), config.model);
	root.insert(QStringLiteral("messages"), messages);
	root.insert(QStringLiteral("max_tokens"), 16);
	root.insert(QStringLiteral("temperature"), 0.7);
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
		model = QStringLiteral("deepseek-ai/DeepSeek-R1-0528-Qwen3-8B");
	}

	apiKey = apiKey.trimmed();
	provider = provider.trimmed().toLower();
	if (provider.isEmpty())
	{
		provider = QStringLiteral("siliconflow");
	}
	timeoutMilliseconds = qBound(gs_minimumTimeoutMilliseconds, timeoutMilliseconds, gs_maximumTimeoutMilliseconds);
	maximumWordLength = qBound(gs_minimumRewardWordMaximumLength, maximumWordLength,
		gs_maximumRewardWordMaximumLength);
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
	QRegularExpressionMatchIterator iterator = s_tokenExpression.globalMatch(text);
	while (iterator.hasNext())
	{
		const QString candidate = NormalizeRewardWord(iterator.next().captured(0), boundedMaximumLength);
		if (!candidate.isEmpty())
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

WordProvider::WordProvider(QObject *pParent)
	: QObject(pParent)
{
}

WordProvider::~WordProvider() = default;

LocalWordProvider::LocalWordProvider(QObject *pParent)
	: LocalWordProvider(defaultWords(), pParent)
{
}

LocalWordProvider::LocalWordProvider(const QStringList &words, QObject *pParent)
	: WordProvider(pParent)
	, m_words()
	, m_nextWordIndex(0)
{
	for (const QString &word : words)
	{
		const QString normalizedWord = NormalizeRewardWord(word, 8);
		if (!normalizedWord.isEmpty() && !m_words.contains(normalizedWord))
		{
			m_words.append(normalizedWord);
		}
	}

	if (m_words.isEmpty())
	{
		m_words = defaultWords();
	}
}

void LocalWordProvider::requestWord(const WordProviderRequest &request)
{
	const int maximumLength = qBound(gs_minimumRewardWordMaximumLength, request.maximumLength,
		gs_maximumRewardWordMaximumLength);
	const QStringList excludedWords = NormalizedExcludedWords(request.excludedWords, maximumLength);
	QString selectedWord;

	for (int offset = 0; offset < m_words.size(); ++offset)
	{
		const int index = (m_nextWordIndex + offset) % m_words.size();
		const QString candidate = NormalizeRewardWord(m_words.at(index), maximumLength);
		if (!candidate.isEmpty() && !excludedWords.contains(candidate))
		{
			selectedWord = candidate;
			m_nextWordIndex = (index + 1) % m_words.size();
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

	QNetworkRequest networkRequest(QUrl(m_config.endpoint));
	networkRequest.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
	networkRequest.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + m_config.apiKey.toUtf8());

	m_pCurrentReply = m_pNetworkAccessManager->post(networkRequest, BuildRequestBody(m_config, m_currentRequest));
	QNetworkReply *pReply = m_pCurrentReply;
	m_pTimeoutTimer->start(m_config.timeoutMilliseconds);
	connect(pReply, &QNetworkReply::finished, this, [this, pReply]()
	{
		handleReplyFinished(pReply);
	});
}

bool SiliconFlowWordProvider::isConfigured() const
{
	return m_config.hasApiKey();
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
	emit wordFailed(QStringLiteral("siliconflow timeout"));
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
	const QByteArray body = pReply->readAll();
	pReply->deleteLater();
	if (networkError != QNetworkReply::NoError)
	{
		emit wordFailed(QStringLiteral("siliconflow network error"));
		return;
	}

	const QString word = WordFromReplyBody(body, m_currentRequest.maximumLength);
	const QStringList excludedWords = NormalizedExcludedWords(m_currentRequest.excludedWords,
		m_currentRequest.maximumLength);
	if (word.isEmpty() || excludedWords.contains(word))
	{
		emit wordFailed(QStringLiteral("siliconflow invalid word"));
		return;
	}

	emit wordReady(word);
}

void SiliconFlowWordProvider::emitFailureLater(const QString &reason)
{
	QTimer::singleShot(0, this, [this, reason]()
	{
		emit wordFailed(reason);
	});
}

} // namespace typegame
