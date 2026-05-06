/* -------------------------------------------------------------------------
//    文件名      ：    word_provider.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-04
//    功能描述    ：    太空大战奖励单词提供器接口与实现
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_WORD_PROVIDER_H__
#define __TYPEGAME_WORD_PROVIDER_H__

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

namespace typegame {

struct WordProviderRequest
{
	int maximumLength = 8;
	QString domain = QStringLiteral("random");
	QStringList excludedWords;
};

struct SiliconFlowConfig
{
	bool enabled = true;
	QString provider = QStringLiteral("siliconflow");
	QString endpoint = QStringLiteral("https://api.siliconflow.cn/v1/chat/completions");
	QString model = QStringLiteral("THUDM/GLM-4-9B-0414");
	QStringList fallbackModels = QStringList() << QStringLiteral("Qwen/Qwen3-8B");
	QString apiKey;
	int timeoutMilliseconds = 3000;
	int maximumWordLength = 10;
	int maxTokens = 12;
	double temperature = 0.3;
	double topP = 0.8;
	bool enableThinking = false;

	static SiliconFlowConfig defaults();
	static SiliconFlowConfig fromDefaultLocations();
	void normalize();
	bool hasApiKey() const;
};

QString NormalizeRewardWord(const QString &word, int maximumLength);
QString ExtractRewardWord(const QString &text, int maximumLength);
bool IsValidRewardWord(const QString &word, int maximumLength);
QStringList RewardDomainIds(bool includeRandom = true);
QString NormalizeRewardDomain(const QString &domain);
QString RewardDomainPromptName(const QString &domain);

class WordProvider : public QObject
{
	Q_OBJECT

public:
	explicit WordProvider(QObject *pParent = nullptr);
	~WordProvider() override;

	WordProvider(const WordProvider &other) = delete;
	WordProvider &operator=(const WordProvider &other) = delete;

	virtual void requestWord(const WordProviderRequest &request) = 0;

signals:
	void wordReady(const QString &word);
	void wordFailed(const QString &reason);
};

class LocalWordProvider : public WordProvider
{
	Q_OBJECT

public:
	explicit LocalWordProvider(QObject *pParent = nullptr);
	LocalWordProvider(const QStringList &words, QObject *pParent);

	void requestWord(const WordProviderRequest &request) override;

	static QStringList defaultWords();

private:
	QHash<QString, QStringList> m_wordsByDomain;
	QHash<QString, int> m_nextWordIndexes;
};

class SiliconFlowWordProvider : public WordProvider
{
	Q_OBJECT

public:
	explicit SiliconFlowWordProvider(const SiliconFlowConfig &config, QObject *pParent = nullptr);
	~SiliconFlowWordProvider() override;

	void requestWord(const WordProviderRequest &request) override;
	bool isConfigured() const;

private:
	void cancelCurrentRequest();
	void requestNextModel();
	void handleTimeout();
	void handleReplyFinished(QNetworkReply *pReply);
	void retryNextModelOrFail(const QString &reason);
	void emitFailureLater(const QString &reason);

	SiliconFlowConfig m_config;
	QNetworkAccessManager *m_pNetworkAccessManager;
	QNetworkReply *m_pCurrentReply;
	QTimer *m_pTimeoutTimer;
	WordProviderRequest m_currentRequest;
	QStringList m_pendingModels;
	QString m_currentModel;
};

} // namespace typegame

#endif // __TYPEGAME_WORD_PROVIDER_H__
