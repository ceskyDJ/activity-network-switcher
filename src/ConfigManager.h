#pragma once

#include <QString>
#include <QJsonObject>
#include <QMap>

class ConfigManager
{
public:
    explicit ConfigManager(const QString& configPath);
    
    bool isValid() const { return m_valid; }
    QString getNetworkForActivity(const QString& activityId) const;
    QString getDefaultNetwork() const;
    QMap<QString, QString> getAllMappings() const { return m_activityNetworkMap; }
    
    // Settings getters
    bool getAutoConnect() const;
    int getSwitchDelayMs() const;
    int getRetryAttempts() const;

private:
    bool loadConfig(const QString& configPath);
    
    bool m_valid;
    QMap<QString, QString> m_activityNetworkMap;
    QJsonObject m_config;
    QString m_defaultNetwork;
};
