#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>

class NetworkManager : public QObject
{
    Q_OBJECT

public:
    explicit NetworkManager(QObject *parent = nullptr);
    ~NetworkManager() = default;

    bool initialize();
    bool switchToNetwork(const QString& networkName);
    QStringList getAvailableNetworks();
    QString getCurrentActiveNetwork();

private:
    bool executeNmcli(const QStringList& arguments);
    QStringList executeNmcliWithOutput(const QStringList& arguments);
};
