/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "ServiceMaintainer.h"
#include <QMainWindow>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QLabel>
#include <QFileDialog>
#include <QTextStream>
#include <QStandardPaths>
#include <QProgressBar>
#include <QStatusBar>
#include <QSettings>
#include <QComboBox>
#include <QSpacerItem>
#include <QSizePolicy>
#include <QCoreApplication>
#include <QCloseEvent>
#include <QMessageBox>
#include <QListWidget>
#include <QListWidgetItem>
#include <QCheckBox>

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QActionGroup>

#include <QList>
#include <QTimer>
#include <QDateTime>

class MainWindow : public QMainWindow {
Q_OBJECT
public:
    MainWindow(QWidget *parent = nullptr);
    bool activeDownloads();
private:
    void setupConnections();
    void setupUI();
    void updateResponsiveLayout();

    QWidget *m_centralWidget;
    QBoxLayout *m_layout;
    QWidget *m_controlsWidget;
    QVBoxLayout *m_controlsLayout;
    QWidget *m_listWidget;
    QVBoxLayout *m_listLayout;
    QHBoxLayout *m_linkLayout;
    QHBoxLayout *m_optionsLayout;
    QHBoxLayout *m_bottomLayout;
    QLineEdit *m_linkBox;
    QPushButton *m_downloadButton;
    QPushButton *m_clearFinishedButton;
    QPushButton *m_getEngineButton;
    ServiceMaintainer *m_maintainer;
    QMenu *m_optionsMenu;
    QMenu *m_viewMenu;
    QMenu *m_itemSizeMenu;
    QMenu *m_buildMenu;
    QMenu *m_advancedMenu;
    QMenu *m_cookiesMenu;
    QAction *m_customOptionsAction;
    QAction *m_sponsorBlockAction;
    QAction *m_aboutAction;
    QAction *m_quitAction;
    QAction *m_deleteAction;
    QSpacerItem *m_spacer;

    QListWidget *m_list;
    
    QRadioButton *m_bothButton;
    QRadioButton *m_videoButton;
    QRadioButton *m_audioButton;

    QComboBox *m_qualityBox;
    QComboBox *m_conversionBox;
    QCheckBox *m_subtitlesBox;
    QCheckBox *m_metadataBox;

    QAction *m_chooseLocationAction;
    QAction *m_chooseNightlyAction;
    QAction *m_chooseStableAction;
    QActionGroup *m_versionGroup;
    QAction *m_savePlaylistInFolderAction;
    QAction *m_saveThumbnailAction;
    QAction *m_forceIPv4Action;
    QAction *m_cookiesFileAction;
    QActionGroup *m_cookiesGroup;

    QAction *m_thumbnailVisibilityAction;
    QAction *m_lockVerticalLayoutAction;
    QActionGroup *m_itemSizeGroup;

    QString m_downloadLocation;
    QString m_cookiesFile;
    bool m_savePlaylistInFolder;
    bool m_saveThumbnail;
    bool m_firstLaunch;
    bool m_nightlyService;
    bool m_forceIPv4;
    bool m_thumbnailVisibility;
    bool m_lockVerticalLayout;
    int m_itemHeight;
    QString m_cookies;
    QDateTime m_lastEngineUpdate;

    QLabel *m_locationLabel;
    
    int m_lastLength = 0;
    bool m_isWideLayout = false;
protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    
private slots:
    void getServiceSlot();
    void setDownloadReadiness(); // Updates downloadButton status
    void toggleQualityOptions();
    void engineDownloading();
    void engineDownloaded(int exit);
    void changeLocation();
    void changeSavePlaylistInFolder();
    void changeSaveThumbnail();
    void updateLocationLabel();
    void changeNightlyService();
    void changeForceIPv4();
    void chooseCookiesFile();

    void startDownload();
    void clearFinishedDownloads();
    void itemFinished();

    void sponsorBlockPage();
    void aboutPage();
    void changeThumbnailVisibility();
    void changeLockVerticalLayout();
    void changeItemHeight(int height);
    void changeCookies(const QString &browser);
    void setGetEngineButton();
    void customOptionsSlot();
    void setClearFinishedButton();
};
