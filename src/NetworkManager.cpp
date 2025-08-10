#include "NetworkManager.h"
#include <QDebug>
#include <QProcess>
#include <QStandardPaths>
#include <QRegularExpression>

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
{
}

bool NetworkManager::initialize()
{
    // Check if nmcli is available
    QString nmcliPath = QStandardPaths::findExecutable("nmcli");
    if (nmcliPath.isEmpty()) {
        qCritical() << "nmcli not found in PATH";
        return false;
    }

    // Test nmcli connection
    QStringList output = executeNmcliWithOutput(QStringList() << "general" << "status");
    if (output.isEmpty()) {
        qCritical() << "Cannot communicate with NetworkManager via nmcli";
        return false;
    }

    qInfo() << "NetworkManager initialized successfully via nmcli";
    return true;
}

QString NetworkManager::getCurrentActiveNetwork()
{
    // Get currently active ethernet connection
    QStringList output = executeNmcliWithOutput(
        QStringList() << "connection" << "show" << "--active"
    );
    
    for (const QString& line : output) {
        if (line.contains("ethernet") || line.contains("802-3-ethernet")) {
            // Parse nmcli connection show output
            // Format: NAME  UUID  TYPE  DEVICE
            QStringList parts = line.split(QRegularExpression("\\s{2,}"));
            if (!parts.isEmpty()) {
                QString name = parts.first().trimmed();
                if (!name.isEmpty()) {
                    qDebug() << "Current active ethernet connection:" << name;
                    return name;
                }
            }
        }
    }
    
    qDebug() << "No active ethernet connection found";
    return QString();
}

bool NetworkManager::switchToNetwork(const QString& networkName)
{
    // Check if the target network is already active
    QString currentNetwork = getCurrentActiveNetwork();
    if (currentNetwork == networkName) {
        qInfo() << "Network" << networkName << "is already active, no switch needed";
        return true;
    }
    
    if (!currentNetwork.isEmpty()) {
        qInfo() << "Switching from" << currentNetwork << "to" << networkName;
    } else {
        qInfo() << "Activating network:" << networkName;
    }
    
    // First, check if the connection exists
    QStringList allConnections = executeNmcliWithOutput(
        QStringList() << "connection" << "show"
    );
    
    bool connectionExists = false;
    for (const QString& line : allConnections) {
        if (line.startsWith(networkName + " ")) {
            connectionExists = true;
            break;
        }
    }
    
    if (!connectionExists) {
        qWarning() << "Connection does not exist:" << networkName;
        return false;
    }
    
    // Try to bring up the desired connection
    bool success = executeNmcli(QStringList() << "connection" << "up" << networkName);
    
    if (success) {
        qInfo() << "Successfully activated network:" << networkName;
    } else {
        qWarning() << "Failed to activate network:" << networkName;
    }
    
    return success;
}

QStringList NetworkManager::getAvailableNetworks()
{
    QStringList networks;
    
    // Get list of all ethernet connections (both active and inactive)
    QStringList output = executeNmcliWithOutput(
        QStringList() << "connection" << "show"
    );
    
    for (const QString& line : output) {
        // Parse nmcli connection show output
        // Format: NAME  UUID  TYPE  DEVICE
        if (line.contains("ethernet") || line.contains("802-3-ethernet")) {
            // Split by multiple spaces/tabs
            QStringList parts = line.split(QRegularExpression("\\s{2,}"));
            if (!parts.isEmpty()) {
                QString name = parts.first().trimmed();
                if (!name.isEmpty() && !networks.contains(name)) {
                    networks << name;
                }
            }
        }
    }
    
    return networks;
}

bool NetworkManager::executeNmcli(const QStringList& arguments)
{
    QProcess process;
    process.start("nmcli", arguments);
    process.waitForFinished(10000); // 10 second timeout
    
    int exitCode = process.exitCode();
    if (exitCode != 0) {
        qWarning() << "nmcli command failed:" << arguments.join(" ");
        qWarning() << "Error:" << process.readAllStandardError();
        return false;
    }
    
    return true;
}

QStringList NetworkManager::executeNmcliWithOutput(const QStringList& arguments)
{
    QProcess process;
    process.start("nmcli", arguments);
    process.waitForFinished(10000); // 10 second timeout
    
    if (process.exitCode() != 0) {
        qWarning() << "nmcli command failed:" << arguments.join(" ");
        qWarning() << "Error:" << process.readAllStandardError();
        return QStringList();
    }
    
    QString output = process.readAllStandardOutput();
    return output.split('\n', Qt::SkipEmptyParts);
}
