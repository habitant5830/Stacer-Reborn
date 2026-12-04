#include "app.h"
#include "ui_app.h"
#include "utilities.h"
#include <QStyle>
#include <QDebug>
#include <QGridLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <QFrame>
#include <QHBoxLayout>

App::~App()
{
    delete ui;
}

App::App(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::App),
    mPageStack(new QStackedWidget(this)),
    mTrayIcon(AppManager::ins()->getTrayIcon()),
    mTrayMenu(new QMenu(this))
{
    ui->setupUi(this);

    init();
}

void App::init()
{
    setGeometry(
        QStyle::alignedRect(Qt::LeftToRight, Qt::AlignCenter,
            size(), qApp->desktop()->availableGeometry())
    );

    ui->horizontalLayout->setContentsMargins(0, 0, 0, 0);
    ui->horizontalLayout->setSpacing(0);

    dashboardPage = new DashboardPage(mPageStack);
    startupAppsPage = new StartupAppsPage(mPageStack);
    searchPage = new SearchPage(mPageStack);
    systemCleanerPage = new SystemCleanerPage(mPageStack);
    servicesPage = new ServicesPage(mPageStack);
    processPage = new ProcessesPage(mPageStack);
    helpersPage = new HelpersPage(mPageStack);
    uninstallerPage = new UninstallerPage(mPageStack);
    resourcesPage = new ResourcesPage(mPageStack);
    settingsPage = new SettingsPage(mPageStack);

    ui->pageContentLayout->addWidget(mPageStack);

    mListPages = {
        dashboardPage, startupAppsPage, systemCleanerPage, searchPage,
        servicesPage, processPage, uninstallerPage, resourcesPage,
        helpersPage, settingsPage
    };

    // Optional platform-specific pages.
    bool hasAptSourceManager = ToolManager::ins()->checkSourceRepository();

    if (hasAptSourceManager) {
        aptSourceManagerPage = new APTSourceManagerPage(mPageStack);
        mListPages.append(aptSourceManagerPage);
    } else {
        ui->btnAptSourceManager->hide();
    }

    bool checkDesktopSession =
        QString(qgetenv("DESKTOP_SESSION")).contains(
            QRegExp("ubuntu", Qt::CaseInsensitive)
        );

    bool checkDistribution =
        SystemInfo().getDistribution().contains(
            QRegExp("ubuntu", Qt::CaseInsensitive)
        );

    bool hasGnomeSettings = checkDesktopSession || checkDistribution;

    if (hasGnomeSettings) {
        gnomeSettingsPage = new GnomeSettingsPage(mPageStack);
        mListPages.append(gnomeSettingsPage);
    } else {
        ui->btnGnomeSettings->hide();
    }

    // Add all existing tool pages to the stack.
    for (QWidget *page : mListPages) {
        mPageStack->addWidget(page);
    }

    // The sidebar is no longer part of the main interface.
    ui->horizontalLayout->removeWidget(ui->sidebar);
    ui->sidebar->hide();

    ui->pageContent->setSizePolicy(
        QSizePolicy::Expanding,
        QSizePolicy::Expanding
    );

    ui->horizontalLayout->setStretch(0, 1);

    ui->pageContentLayout->setContentsMargins(0, 0, 0, 0);
    ui->pageContentLayout->setSpacing(0);

    // Create a compact header with Home, page title and Feedback.
    QWidget *header = new QWidget(ui->pageContent);
    header->setObjectName("appHeader");

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(18, 10, 18, 10);
    headerLayout->setSpacing(12);

    ui->pageContentLayout->removeWidget(ui->pageTitle);
    ui->pageTitle->setParent(header);
    ui->pageTitle->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    QPushButton *homeButton = new QPushButton(tr("Home"), header);
    homeButton->setObjectName("homeButton");
    homeButton->setCursor(Qt::PointingHandCursor);
    homeButton->hide();

    connect(homeButton, &QPushButton::clicked, this, [this]() {
        pageClick(dashboardPage);
    });

    QPushButton *feedbackButton = new QPushButton(tr("Feedback"), header);
    feedbackButton->setObjectName("feedbackButton");
    feedbackButton->setCursor(Qt::PointingHandCursor);

    connect(feedbackButton, &QPushButton::clicked, this, [this]() {
        on_btnFeedback_clicked();
    });

    headerLayout->addWidget(homeButton);
    headerLayout->addWidget(ui->pageTitle);
    headerLayout->addStretch();
    headerLayout->addWidget(feedbackButton);

    ui->pageContentLayout->insertWidget(0, header);

    // Create the dashboard's three category cards.
    QWidget *categories = new QWidget(dashboardPage);

    QGridLayout *categoriesLayout = new QGridLayout(categories);
    categoriesLayout->setContentsMargins(0, 0, 0, 0);
    categoriesLayout->setSpacing(12);

    auto addCategory = [this, categories, categoriesLayout](
        const QString &title,
        const QList<QPair<QString, QWidget *>> &items,
        int column
    ) {
        QFrame *card = new QFrame(categories);
        card->setObjectName("dashboardToolCategory");

        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(12, 10, 12, 12);
        cardLayout->setSpacing(10);

        QLabel *heading = new QLabel(title, card);
        heading->setObjectName("dashboardCategoryTitle");
        cardLayout->addWidget(heading);

        QGridLayout *tileLayout = new QGridLayout;
        tileLayout->setSpacing(8);

        for (int i = 0; i < items.size(); ++i) {
            QPushButton *tile = new QPushButton(items.at(i).first, card);
            tile->setObjectName("dashboardToolTile");
            tile->setMinimumHeight(42);
            tile->setCursor(Qt::PointingHandCursor);

            QWidget *target = items.at(i).second;

            connect(tile, &QPushButton::clicked, this, [this, target]() {
                pageClick(target);
            });

            tileLayout->addWidget(tile, i / 2, i % 2);
        }

        cardLayout->addLayout(tileLayout);
        categoriesLayout->addWidget(card, 0, column);
    };

    // System category.
    QList<QPair<QString, QWidget *>> systemItems;

    systemItems
        << qMakePair(tr("Startup Apps"), static_cast<QWidget *>(startupAppsPage))
        << qMakePair(tr("Services"), static_cast<QWidget *>(servicesPage))
        << qMakePair(tr("Processes"), static_cast<QWidget *>(processPage))
        << qMakePair(tr("Uninstaller"), static_cast<QWidget *>(uninstallerPage));

    // Maintenance category.
    QList<QPair<QString, QWidget *>> maintenanceItems;

    maintenanceItems
        << qMakePair(tr("System Cleaner"), static_cast<QWidget *>(systemCleanerPage))
        << qMakePair(tr("File Search"), static_cast<QWidget *>(searchPage));

    if (hasAptSourceManager) {
        maintenanceItems
            << qMakePair(tr("APT Repository Manager"),
                        static_cast<QWidget *>(aptSourceManagerPage));
    }

    // Tools and settings category.
    QList<QPair<QString, QWidget *>> toolsItems;

    toolsItems
        << qMakePair(tr("Resources"), static_cast<QWidget *>(resourcesPage))
        << qMakePair(tr("Helpers"), static_cast<QWidget *>(helpersPage))
        << qMakePair(tr("Settings"), static_cast<QWidget *>(settingsPage));

    if (hasGnomeSettings) {
        toolsItems
            << qMakePair(tr("GNOME Settings"),
                        static_cast<QWidget *>(gnomeSettingsPage));
    }

    addCategory(tr("SYSTEM"), systemItems, 0);
    addCategory(tr("MAINTENANCE"), maintenanceItems, 1);
    addCategory(tr("TOOLS & SETTINGS"), toolsItems, 2);

    QGridLayout *dashboardLayout =
        qobject_cast<QGridLayout *>(dashboardPage->layout());

    dashboardLayout->addWidget(categories, 2, 0, 1, 3);
    dashboardLayout->setRowStretch(0, 3);
    dashboardLayout->setRowStretch(2, 2);

    // Retain Dashboard and Settings in the system tray menu.
    mListSidebarButtons = {
        ui->btnDash,
        ui->btnSettings
    };

    clickSidebarButton(dashboardPage->windowTitle());

    createTrayActions();

    mTrayIcon->show();

    createQuitMessageBox();
}

void App::createQuitMessageBox()
{
    mBtnQuit = new QPushButton(tr("Quit"), this);
    mBtnQuit->setAccessibleName("danger");
    mBtnContinue = new QPushButton(tr("Continue"), this);
    mBtnContinue->setAccessibleName("primary");
    mQuitMsgBox = new QMessageBox(this);
    QCheckBox *check = new QCheckBox("Don't ask again.");
    check->setAccessibleName("circle");
    mQuitMsgBox->setWindowTitle(tr("Quit"));
    mQuitMsgBox->setText(tr("Will the program continue to work in the system tray?"));
    mQuitMsgBox->addButton(mBtnQuit, QMessageBox::YesRole);
    mQuitMsgBox->addButton(mBtnContinue, QMessageBox::NoRole);
    mQuitMsgBox->setCheckBox(check);

    connect(check, &QCheckBox::toggled, [this](bool checked) {
        SettingManager::ins()->setAppQuitDialogDontAsk(checked);
    });
}

void App::closeEvent(QCloseEvent *event)
{
    if (SettingManager::ins()->getAppQuitDialogDontAsk()) {
        if (SettingManager::ins()->getAppQuitDialogChoice() == "close") {
            event->accept();
        } else {
            event->ignore();
            hide();
        }
    } else {
        mQuitMsgBox->exec();
        if (mQuitMsgBox->clickedButton() == mBtnContinue) {
            SettingManager::ins()->setAppQuitDialogChoice("hide");
            event->ignore();
            hide();
        } else if (mQuitMsgBox->clickedButton() == mBtnQuit) {
            SettingManager::ins()->setAppQuitDialogChoice("close");
            event->accept();
        } else {
            event->ignore();
        }
    }
}

void App::createTrayActions()
{
    for (QPushButton *button: mListSidebarButtons) {
        QString toolTip = button->toolTip();
        QAction *action = new QAction(toolTip, this);
        connect(action, &QAction::triggered, [=] {
            clickSidebarButton(toolTip, true);
        });
        connect(mTrayIcon, &QSystemTrayIcon::activated, this, [=](QSystemTrayIcon::ActivationReason){
            setVisible(true);
            activateWindow();	
        });

        mTrayMenu->addAction(action);
    }

    mTrayMenu->addSeparator();

    QAction *quitAction = new QAction(tr("Quit"), this);
    connect(quitAction, &QAction::triggered, [=] {qApp->quit();});
    mTrayMenu->addAction(quitAction);

    mTrayIcon->setContextMenu(mTrayMenu);
}

void App::clickSidebarButton(QString pageTitle, bool isShow)
{
    QWidget *selectedWidget = getPageByTitle(pageTitle);
    if (selectedWidget) {
        pageClick(selectedWidget);
        checkSidebarButtonByTooltip(pageTitle);
    } else {
        pageClick(mListPages.first());
    }
    setVisible(isShow);
    if (isShow) activateWindow();
}

void App::checkSidebarButtonByTooltip(const QString &text)
{
    for (QPushButton *button: mListSidebarButtons) {
        if (button->toolTip() == text) {
            button->setChecked(true);
        }
    }
}

QWidget* App::getPageByTitle(const QString &title)
{
    for (QWidget *page: mListPages) {
        if (page->windowTitle() == title) {
            return page;
        }
    }
    return nullptr;
}

void App::pageClick(QWidget *widget)
{
    if (!widget)
        return;

    ui->pageTitle->setText(widget->windowTitle());
    mPageStack->setCurrentWidget(widget);

    QPushButton *homeButton = findChild<QPushButton *>("homeButton");

    if (homeButton)
        homeButton->setVisible(widget != dashboardPage);
}

void App::on_btnDash_clicked()
{
    pageClick(dashboardPage);
}

void App::on_btnStartupApps_clicked()
{
    pageClick(startupAppsPage);
}

void App::on_btnSystemCleaner_clicked()
{
    pageClick(systemCleanerPage);
}

void App::on_btnSearch_clicked()
{
    pageClick(searchPage);
}

void App::on_btnServices_clicked()
{
    pageClick(servicesPage);
}

void App::on_btnUninstaller_clicked()
{
    pageClick(uninstallerPage);
}

void App::on_btnProcesses_clicked()
{
    pageClick(processPage);
}

void App::on_btnResources_clicked()
{
    pageClick(resourcesPage);
}

void App::on_btnHelpers_clicked()
{
    pageClick(helpersPage);
}

void App::on_btnAptSourceManager_clicked()
{
    pageClick(aptSourceManagerPage);
}

void App::on_btnGnomeSettings_clicked()
{
    pageClick(gnomeSettingsPage);
}

void App::on_btnSettings_clicked()
{
    pageClick(settingsPage);
}

void App::on_btnFeedback_clicked()
{
    if (feedback.isNull()) {
        feedback = QSharedPointer<Feedback>(new Feedback(this));
    }
    feedback->show();
}
