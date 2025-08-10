#pragma once

#include <QObject>
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QThread>
#include <memory>

class NetworkManager;
class ConfigManager;

class ActivityMonitor : public QObject
{
    Q_OBJECT

public:
    explicit ActivityMonitor(std::unique_ptr<NetworkManager> networkManager, 
                           ConfigManager* config, 
                           QObject *parent = nullptr);
    ~ActivityMonitor();

    bool initialize();

private slots:
    void onCurrentActivityChanged(const QString &activityId);
    void onServiceRegistered();

private:
    bool connectToActivityManager();
    void switchToNetworkWithRetry(const QString& networkName);
    
    std::unique_ptr<NetworkManager> m_networkManager;
    ConfigManager* m_config;
    QDBusConnection m_dbusConnection;
    QDBusServiceWatcher* m_serviceWatcher;
    QString m_currentActivity;
};
