#include "ActivityMonitor.h"
#include "NetworkManager.h"
#include "ConfigManager.h"
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QTimer>
#include <QDebug>

ActivityMonitor::ActivityMonitor(std::unique_ptr<NetworkManager> networkManager,
                               ConfigManager* config,
                               QObject *parent)
    : QObject(parent)
    , m_networkManager(std::move(networkManager))
    , m_config(config)
    , m_dbusConnection(QDBusConnection::sessionBus())
    , m_serviceWatcher(nullptr)
{
}

ActivityMonitor::~ActivityMonitor() = default;

bool ActivityMonitor::initialize()
{
    if (!m_dbusConnection.isConnected()) {
        qCritical() << "Cannot connect to session D-Bus";
        return false;
    }

    // Set up service watcher for KDE Activity Manager
    m_serviceWatcher = new QDBusServiceWatcher(
        "org.kde.ActivityManager",
        m_dbusConnection,
        QDBusServiceWatcher::WatchForRegistration,
        this);

    connect(m_serviceWatcher, &QDBusServiceWatcher::serviceRegistered,
            this, &ActivityMonitor::onServiceRegistered);

    return connectToActivityManager();
}

bool ActivityMonitor::connectToActivityManager()
{
    // Connect to activity changes signal
    bool connected = m_dbusConnection.connect(
        "org.kde.ActivityManager",
        "/ActivityManager/Activities",
        "org.kde.ActivityManager.Activities",
        "CurrentActivityChanged",
        this,
        SLOT(onCurrentActivityChanged(QString)));

    if (!connected) {
        qWarning() << "Failed to connect to CurrentActivityChanged signal";
        return false;
    }

    // Get current activity
    QDBusInterface interface("org.kde.ActivityManager",
                           "/ActivityManager/Activities",
                           "org.kde.ActivityManager.Activities",
                           m_dbusConnection);

    QDBusReply<QString> reply = interface.call("CurrentActivity");
    if (reply.isValid()) {
        m_currentActivity = reply.value();
        qInfo() << "Current activity:" << m_currentActivity;
        onCurrentActivityChanged(m_currentActivity);
    } else {
        qWarning() << "Failed to get current activity:" << reply.error().message();
    }

    return true;
}

void ActivityMonitor::onCurrentActivityChanged(const QString &activityId)
{
    if (activityId == m_currentActivity) {
        return;
    }

    qInfo() << "Activity changed from" << m_currentActivity << "to" << activityId;
    m_currentActivity = activityId;

    QString networkName = m_config->getNetworkForActivity(activityId);
    
    // If no specific network is configured for this activity, use default
    if (networkName.isEmpty()) {
        networkName = m_config->getDefaultNetwork();
        if (!networkName.isEmpty()) {
            qInfo() << "No specific network configured for activity" << activityId 
                   << ", using default network:" << networkName;
        }
    } else {
        qInfo() << "Using configured network for activity" << activityId << ":" << networkName;
    }

    if (!networkName.isEmpty()) {
        // Check if target network is already active before switching
        QString currentNetwork = m_networkManager->getCurrentActiveNetwork();
        if (currentNetwork == networkName) {
            qInfo() << "Target network" << networkName << "is already active, no action needed";
            return;
        }
        
        // Add delay if configured
        int delayMs = m_config->getSwitchDelayMs();
        if (delayMs > 0) {
            qInfo() << "Delaying network switch by" << delayMs << "ms";
            QTimer::singleShot(delayMs, [this, networkName]() {
                switchToNetworkWithRetry(networkName);
            });
        } else {
            switchToNetworkWithRetry(networkName);
        }
    } else {
        qInfo() << "No network configured for activity:" << activityId 
               << "and no default network set";
    }
}

void ActivityMonitor::switchToNetworkWithRetry(const QString& networkName)
{
    int maxRetries = m_config->getRetryAttempts();
    
    for (int attempt = 1; attempt <= maxRetries; ++attempt) {
        qInfo() << "Switching to network:" << networkName << "(attempt" << attempt << "of" << maxRetries << ")";
        
        if (m_networkManager->switchToNetwork(networkName)) {
            qInfo() << "Successfully switched to network:" << networkName;
            return;
        }
        
        if (attempt < maxRetries) {
            qWarning() << "Failed to switch to network, retrying in 2 seconds...";
            QThread::sleep(2);
        }
    }
    
    qCritical() << "Failed to switch to network after" << maxRetries << "attempts:" << networkName;
}

void ActivityMonitor::onServiceRegistered()
{
    qInfo() << "Activity Manager service registered, reconnecting...";
    connectToActivityManager();
}
