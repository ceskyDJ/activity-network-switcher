#include <QCoreApplication>
#include <QCommandLineParser>
#include <QDebug>
#include <csignal>
#include "ActivityMonitor.h"
#include "NetworkManager.h"
#include "ConfigManager.h"

std::unique_ptr<ActivityMonitor> monitor;

void signalHandler(int signal) {
    qDebug() << "Received signal" << signal << ", shutting down...";
    if (monitor) {
        monitor.reset();
    }
    QCoreApplication::quit();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("ActivityNetworkSwitcher");
    app.setApplicationVersion("1.0.0");

    // Set up command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("Switches Ethernet networks based on KDE Plasma activities");
    parser.addHelpOption();
    parser.addVersionOption();
    
    QCommandLineOption configOption(QStringList() << "c" << "config",
                                   "Configuration file path",
                                   "config",
                                   "/usr/local/etc/activity-network-switcher/config.json");
    parser.addOption(configOption);
    
    parser.process(app);

    // Set up signal handlers
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    try {
        // Load configuration
        ConfigManager config(parser.value(configOption));
        if (!config.isValid()) {
            qCritical() << "Failed to load configuration from" << parser.value(configOption);
            return 1;
        }

        // Initialize NetworkManager
        auto networkManager = std::make_unique<NetworkManager>();
        if (!networkManager->initialize()) {
            qCritical() << "Failed to initialize NetworkManager";
            return 1;
        }

        // Initialize ActivityMonitor
        monitor = std::make_unique<ActivityMonitor>(std::move(networkManager), &config);
        if (!monitor->initialize()) {
            qCritical() << "Failed to initialize ActivityMonitor";
            return 1;
        }

        qInfo() << "Activity Network Switcher started successfully";
        return app.exec();
    }
    catch (const std::exception& e) {
        qCritical() << "Exception:" << e.what();
        return 1;
    }
}
