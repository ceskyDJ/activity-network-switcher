#include "ConfigManager.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QDebug>

ConfigManager::ConfigManager(const QString& configPath)
    : m_valid(false)
{
    m_valid = loadConfig(configPath);
}

bool ConfigManager::loadConfig(const QString& configPath)
{
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qCritical() << "Cannot open config file:" << configPath;
        return false;
    }

    QByteArray data = file.readAll();
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);

    if (doc.isNull()) {
        qCritical() << "JSON parse error:" << error.errorString();
        return false;
    }

    m_config = doc.object();
    
    // Parse activity-network mappings
    QJsonObject mappings = m_config["mappings"].toObject();
    for (auto it = mappings.begin(); it != mappings.end(); ++it) {
        m_activityNetworkMap[it.key()] = it.value().toString();
    }

    // Load default network from settings
    QJsonObject settings = m_config["settings"].toObject();
    m_defaultNetwork = settings["default_network"].toString();

    qInfo() << "Loaded" << m_activityNetworkMap.size() << "activity-network mappings";
    if (!m_defaultNetwork.isEmpty()) {
        qInfo() << "Default network set to:" << m_defaultNetwork;
    }
    
    return true;
}

QString ConfigManager::getNetworkForActivity(const QString& activityId) const
{
    return m_activityNetworkMap.value(activityId, QString());
}

QString ConfigManager::getDefaultNetwork() const
{
    return m_defaultNetwork;
}

bool ConfigManager::getAutoConnect() const
{
    return m_config["settings"].toObject()["auto_connect"].toBool(true);
}

int ConfigManager::getSwitchDelayMs() const
{
    return m_config["settings"].toObject()["switch_delay_ms"].toInt(1000);
}

int ConfigManager::getRetryAttempts() const
{
    return m_config["settings"].toObject()["retry_attempts"].toInt(3);
}
