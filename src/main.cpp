#include "controller/controller.h"
#include "repository/csvrepository.h"
#include "repository/jsonrepository.h"
#include "ui/mainwindow.h"

#include <QApplication>
#include <QColor>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QPalette>
#include <QString>
#include <QStringList>
#include <QTextStream>
#include <Qt>
#include <cstdio>
#include <memory>

namespace {

void applyDarkTheme(QApplication& app)
{
    QApplication::setStyle(QStringLiteral("Fusion"));

    QPalette darkPalette;
    const QColor windowBg(30, 31, 34);       // #1e1f22
    const QColor baseBg(43, 45, 48);         // #2b2d30
    const QColor altBaseBg(37, 39, 42);      // #25272a
    const QColor textFg(230, 232, 236);      // #e6e8ec
    const QColor accent(61, 126, 255);       // #3d7eff
    const QColor disabledFg(122, 127, 136);  // #7a7f88
    const QColor placeholderFg(140, 146, 156);

    darkPalette.setColor(QPalette::Window, windowBg);
    darkPalette.setColor(QPalette::WindowText, textFg);
    darkPalette.setColor(QPalette::Base, baseBg);
    darkPalette.setColor(QPalette::AlternateBase, altBaseBg);
    darkPalette.setColor(QPalette::ToolTipBase, baseBg);
    darkPalette.setColor(QPalette::ToolTipText, textFg);
    darkPalette.setColor(QPalette::Text, textFg);
    darkPalette.setColor(QPalette::Button, baseBg);
    darkPalette.setColor(QPalette::ButtonText, textFg);
    darkPalette.setColor(QPalette::BrightText, Qt::white);
    darkPalette.setColor(QPalette::Link, accent);
    darkPalette.setColor(QPalette::Highlight, accent);
    darkPalette.setColor(QPalette::HighlightedText, Qt::white);
    darkPalette.setColor(QPalette::PlaceholderText, placeholderFg);

    darkPalette.setColor(QPalette::Disabled, QPalette::WindowText, disabledFg);
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, disabledFg);
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, disabledFg);
    darkPalette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(56, 59, 66));
    darkPalette.setColor(QPalette::Disabled, QPalette::HighlightedText, disabledFg);

    app.setPalette(darkPalette);

    app.setStyleSheet(QStringLiteral(
        "QToolTip {"
        "  color: #e6e8ec;"
        "  background-color: #2b2d30;"
        "  border: 1px solid #3d7eff;"
        "  padding: 4px 6px;"
        "}"
        "QPushButton {"
        "  background-color: #2f3237;"
        "  border: 1px solid #43474f;"
        "  border-radius: 4px;"
        "  padding: 5px 12px;"
        "}"
        "QPushButton:hover {"
        "  background-color: #383c43;"
        "  border-color: #565c66;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #26292e;"
        "}"
        "QPushButton:disabled {"
        "  background-color: #25272a;"
        "  border-color: #33363c;"
        "  color: #7a7f88;"
        "}"
        "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox {"
        "  background-color: #2b2d30;"
        "  border: 1px solid #43474f;"
        "  border-radius: 4px;"
        "  padding: 4px 6px;"
        "}"
        "QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus {"
        "  border-color: #3d7eff;"
        "}"
        "QTableWidget {"
        "  gridline-color: #36393f;"
        "  border: 1px solid #3a3d42;"
        "  border-radius: 4px;"
        "}"
        "QHeaderView::section {"
        "  background-color: #25272a;"
        "  color: #e6e8ec;"
        "  border: none;"
        "  border-right: 1px solid #36393f;"
        "  border-bottom: 1px solid #3a3d42;"
        "  padding: 6px 8px;"
        "  font-weight: 600;"
        "}"
        "QStatusBar {"
        "  border-top: 1px solid #36393f;"
        "}"
    ));
}

QString findSampleInventoryPath()
{
    const QStringList candidates = {
        QCoreApplication::applicationDirPath() + QStringLiteral("/data/sample_inventory.json"),
        QStringLiteral("data/sample_inventory.json"),
        QStringLiteral("../data/sample_inventory.json"),
        QStringLiteral("../../data/sample_inventory.json")
    };

    for (const QString& candidate : candidates) {
        if (QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
    return {};
}

} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("PC Hardware Inventory Manager"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Desktop inventory manager for PC hardware components."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption storageOption(
        QStringLiteral("storage"),
        QStringLiteral("Storage format to use: json or csv (default: json)."),
        QStringLiteral("format"),
        QStringLiteral("json"));
    const QCommandLineOption fileOption(
        QStringLiteral("file"),
        QStringLiteral("Path to the inventory storage file."),
        QStringLiteral("path"));
    const QCommandLineOption csvOption(
        QStringLiteral("csv"),
        QStringLiteral("Use CSV storage (shorthand for --storage csv)."));

    parser.addOption(storageOption);
    parser.addOption(fileOption);
    parser.addOption(csvOption);
    parser.process(app);

    const QString customFile = parser.value(fileOption).trimmed();
    const bool hasCustomFile = parser.isSet(fileOption) && !customFile.isEmpty();

    bool useCsv = false;
    if (parser.isSet(csvOption)) {
        useCsv = true;
    } else if (parser.isSet(storageOption)) {
        const QString format = parser.value(storageOption).trimmed().toLower();
        if (format == QStringLiteral("csv")) {
            useCsv = true;
        } else if (format == QStringLiteral("json")) {
            useCsv = false;
        } else {
            QTextStream err(stderr);
            err << "Error: Invalid --storage value '" << format
                << "'. Expected 'json' or 'csv'.\n";
            return 1;
        }
    } else if (hasCustomFile && customFile.endsWith(QStringLiteral(".csv"), Qt::CaseInsensitive)) {
        useCsv = true;
    }

    const QString dataFile = hasCustomFile
        ? customFile
        : (useCsv ? QStringLiteral("inventory.csv") : QStringLiteral("inventory.json"));

    const bool shouldSeedSampleData = !hasCustomFile && !QFileInfo::exists(dataFile);

    std::unique_ptr<Repository> repo;
    if (useCsv) {
        repo = std::make_unique<CSVRepository>(dataFile);
    } else {
        repo = std::make_unique<JSONRepository>(dataFile);
    }

    if (shouldSeedSampleData) {
        const QString samplePath = findSampleInventoryPath();
        if (!samplePath.isEmpty()) {
            const JSONRepository sampleRepo(samplePath);
            for (const Item& item : sampleRepo.getAllItems()) {
                repo->addItem(item);
            }
        }
    }

    applyDarkTheme(app);

    const QString storageLabel = QStringLiteral("%1: %2").arg(
        useCsv ? QStringLiteral("CSV") : QStringLiteral("JSON"),
        QDir::toNativeSeparators(dataFile));

    Controller controller(*repo);
    MainWindow window(controller, storageLabel);
    window.show();

    return app.exec();
}
