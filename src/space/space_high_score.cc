#include "space/space_high_score.h"

#include <algorithm>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

namespace typegame {
namespace {

constexpr int gs_maximumHighScoreEntries = 9;
constexpr int gs_maximumPlayerNameLength = 18;
constexpr const char *gs_anonymousPlayerName = "anonymous";

} // namespace

SpaceHighScoreBoard::SpaceHighScoreBoard()
	: SpaceHighScoreBoard(defaultStorageFilePath())
{
}

SpaceHighScoreBoard::SpaceHighScoreBoard(const QString &storageFilePath)
	: m_storageFilePath(storageFilePath)
	, m_entries()
{
}

int SpaceHighScoreBoard::maximumEntryCount()
{
	return gs_maximumHighScoreEntries;
}

QString SpaceHighScoreBoard::storageFilePath() const
{
	return m_storageFilePath;
}

const QVector<SpaceHighScoreEntry> &SpaceHighScoreBoard::entries() const
{
	return m_entries;
}

void SpaceHighScoreBoard::clear()
{
	m_entries.clear();
}

bool SpaceHighScoreBoard::load()
{
	m_entries.clear();
	if (m_storageFilePath.isEmpty())
	{
		return false;
	}

	QFile file(m_storageFilePath);
	if (!file.exists())
	{
		return true;
	}

	if (!file.open(QIODevice::ReadOnly))
	{
		return false;
	}

	const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
	if (!document.isObject())
	{
		return false;
	}

	const QJsonArray entries = document.object().value(QStringLiteral("entries")).toArray();
	for (const QJsonValue &value : entries)
	{
		const QJsonObject object = value.toObject();
		SpaceHighScoreEntry entry;
		entry.name = normalizedName(object.value(QStringLiteral("name")).toString());
		entry.score = object.value(QStringLiteral("score")).toInt(-1);
		if (!entry.name.isEmpty() && entry.score >= 0)
		{
			m_entries.append(entry);
		}
	}

	sortAndTrim();
	return true;
}

bool SpaceHighScoreBoard::save() const
{
	if (m_storageFilePath.isEmpty())
	{
		return false;
	}

	const QFileInfo fileInfo(m_storageFilePath);
	QDir directory;
	if (!directory.mkpath(fileInfo.absolutePath()))
	{
		return false;
	}

	QJsonArray entries;
	for (const SpaceHighScoreEntry &entry : m_entries)
	{
		QJsonObject object;
		object.insert(QStringLiteral("name"), entry.name);
		object.insert(QStringLiteral("score"), entry.score);
		entries.append(object);
	}

	QJsonObject root;
	root.insert(QStringLiteral("entries"), entries);

	QSaveFile file(m_storageFilePath);
	if (!file.open(QIODevice::WriteOnly))
	{
		return false;
	}

	file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	return file.commit();
}

bool SpaceHighScoreBoard::canRecord(int score) const
{
	if (score < 0)
	{
		return false;
	}

	if (m_entries.size() < gs_maximumHighScoreEntries)
	{
		return true;
	}

	return score > m_entries.last().score;
}

bool SpaceHighScoreBoard::addEntry(const QString &name, int score)
{
	QString safeName = normalizedName(name);
	if (safeName.isEmpty())
	{
		safeName = QLatin1String(gs_anonymousPlayerName);
	}

	if (!canRecord(score))
	{
		return false;
	}

	SpaceHighScoreEntry entry;
	entry.name = safeName;
	entry.score = score;
	m_entries.append(entry);
	sortAndTrim();
	return true;
}

QString SpaceHighScoreBoard::defaultStorageFilePath()
{
	QString dataLocation = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	if (dataLocation.isEmpty())
	{
		dataLocation = QDir(QDir::homePath()).filePath(QStringLiteral(".typegame"));
	}

	return QDir(dataLocation).filePath(QStringLiteral("space_high_scores.json"));
}

QString SpaceHighScoreBoard::normalizedName(const QString &name)
{
	return name.trimmed().left(gs_maximumPlayerNameLength);
}

void SpaceHighScoreBoard::sortAndTrim()
{
	std::sort(m_entries.begin(), m_entries.end(), [](const SpaceHighScoreEntry &left,
		const SpaceHighScoreEntry &right)
	{
		if (left.score != right.score)
		{
			return left.score > right.score;
		}

		return QString::localeAwareCompare(left.name, right.name) < 0;
	});

	while (m_entries.size() > gs_maximumHighScoreEntries)
	{
		m_entries.removeLast();
	}
}

} // namespace typegame
