/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "MainWindow.h"
#include "DownloadItem.h"
#include "DownloadError.h"
#include "Service.h"

#include <QLayout>
#include <QMenu>
#include <QDesktopServices>
#include <QStyle>
#include <QGuiApplication>
#include <QStyleHints>
#include <QTimer>
#include <QProcess>
#include <QDir>
#include <QUrl>
#include <QDrag>
#include <QMimeData>
#include <QApplication>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#ifdef Q_OS_LINUX
#include <QDBusMessage>
#include <QDBusConnection>
#elif defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <shlobj.h>
#endif

DownloadItem::DownloadItem (const DownloadConfig &config, QWidget *parent) : QWidget(parent) {
    

    m_ServiceConfig = config;
    m_fullFilePath = ""; // Set on download finish
    m_discardText = tr("Cancel download");
    m_playlistStatus = "";
    m_toolTipErrors = "";
    m_networkManager = new QNetworkAccessManager(this);
    
    m_service = new Service(this);

    m_formatLabel = new QLabel(this);
    if (config.format == 1) {
        m_formatLabel->setPixmap(QIcon::fromTheme(QIcon::ThemeIcon::CameraVideo).pixmap(18, 18));
    } else if (config.format == 2) {
        m_formatLabel->setPixmap(QIcon::fromTheme(QIcon::ThemeIcon::AudioVolumeHigh).pixmap(18, 18));
    } else {
        m_formatLabel->setVisible(false);
    }
    
    m_titleLabel = new QLabel(this);
    m_titleLabel->setMinimumWidth(50);
    m_titleLabel->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_titleLabel->setContentsMargins(4, 0, 0, 0);
    m_titleLabel->installEventFilter(this);
    
    m_thumbnailLabel = new QLabel(this);
    m_thumbnailLabel->setVisible(false);
    m_thumbnailLabel->setFixedSize(0, 0);
    
    m_sizeLabel = new QLabel(this);
    m_sizeLabel->setVisible(false);
    m_progressBar = new QProgressBar(this);
    m_progressBar->setTextVisible(false);
    
    m_percentageLabel = new QLabel(this);
    
    m_mainLayout = new QHBoxLayout(this);
    QHBoxLayout *failLayout = new QHBoxLayout();
    m_titleLayout = new QVBoxLayout();
    m_detailsWidget = new QWidget(this);
    m_detailsLayout = new QHBoxLayout(m_detailsWidget);
    
    m_mainLayout->setContentsMargins(2, 0, 6, 0);
    failLayout->setSpacing(0);
    m_titleLayout->setContentsMargins(0, 0, 0, 0);
    m_titleLayout->setSpacing(0);
    m_detailsLayout->setContentsMargins(4, 0, 0, 0);
    m_detailsLayout->setSpacing(4);

    m_detailsDotLabel = new QLabel("•", m_detailsWidget);
    m_detailsDotLabel->setVisible(false);

    m_formatTextLabel = new QLabel(m_detailsWidget);
    if (config.format == 1) {
        m_formatTextLabel->setText(tr("Video"));
    } else if (config.format == 2) {
        m_formatTextLabel->setText(tr("Audio"));
    } else {
        m_formatTextLabel->setVisible(false);
    }

    m_qualityDotLabel = new QLabel("•", m_detailsWidget);
    m_qualityDotLabel->setVisible(false);

    m_qualityLabel = new QLabel(m_detailsWidget);
    if (config.quality.isEmpty() || config.quality == "0") {
        m_qualityLabel->setText(tr("Best"));
    } else {
        m_qualityLabel->setText(config.quality);
    }

    m_conversionDotLabel = new QLabel("•", m_detailsWidget);
    m_conversionDotLabel->setVisible(false);

    m_conversionLabel = new QLabel(m_detailsWidget);
    if (!config.conversion.isEmpty() && config.conversion != "0") {
        m_conversionLabel->setText(config.conversion);
    } else {
        m_conversionLabel->setVisible(false);
    }

    m_detailsLayout->addWidget(m_detailsDotLabel);
    m_detailsLayout->addWidget(m_formatTextLabel);
    m_detailsLayout->addWidget(m_qualityDotLabel);
    m_detailsLayout->addWidget(m_qualityLabel);
    m_detailsLayout->addWidget(m_conversionDotLabel);
    m_detailsLayout->addWidget(m_conversionLabel);
    m_detailsLayout->addStretch(1);
    m_detailsWidget->setVisible(false);
    
    m_infoIcon = new QLabel(this);
    
    m_restartButton = new QPushButton(this);
    m_discardButton = new QPushButton(this);
    
    m_restartButton->setIcon(QIcon::fromTheme("view-refresh"));
    m_discardButton->setIcon(QIcon::fromTheme("window-close"));
    
    #ifdef Q_OS_WIN
    m_restartButton->setIconSize(QSize(12, 12));
    m_discardButton->setIconSize(QSize(12, 12));
    m_infoIcon->setPixmap(QIcon::fromTheme("dialog-information").pixmap(12, 12));
    #else
    m_restartButton->setIconSize(QSize(14, 14));
    m_discardButton->setIconSize(QSize(14, 14));
    m_infoIcon->setPixmap(QIcon::fromTheme("dialog-information").pixmap(16, 16));
    #endif
    
    m_infoIcon->setVisible(false);
    m_restartButton->setVisible(false);
    m_discardButton->setVisible(false);
    
    m_restartButton->setText(tr("Retry"));
    m_discardButton->setText(tr("Discard"));
    
    m_titleLayout->addWidget(m_titleLabel);
    m_titleLayout->addWidget(m_detailsWidget);

    m_mainLayout->addWidget(m_thumbnailLabel);
    if (config.format >= 1) {
        m_mainLayout->addWidget(m_formatLabel);
    }
    m_mainLayout->addLayout(m_titleLayout, 3);
    m_mainLayout->addWidget(m_infoIcon);
    m_mainLayout->addLayout(failLayout);
    failLayout->addWidget(m_restartButton, 1);
    failLayout->addWidget(m_discardButton, 1);
    m_mainLayout->addWidget(m_sizeLabel);
    m_mainLayout->addWidget(m_progressBar, 1);
    m_mainLayout->addWidget(m_percentageLabel);
    
    m_percentageLabel->setVisible(false);
    m_percentageLabel->setContentsMargins(4, 0, 4, 0);

    setItemHeight(m_itemHeight);
    
    m_downloadLocation = config.downloadLocation;
    m_downloadPhase = "";
    
    /* Service */
    connect(m_service, &Service::downloadStarted, this, &DownloadItem::downloadStarted);
    connect(m_service, &Service::downloadFinished, this, &DownloadItem::downloadFinished);
    connect(m_service, &Service::errorOccurred, this, &DownloadItem::onError);
    connect(m_service, &Service::percentageUpdated, this, &DownloadItem::downloadProgress);
    connect(m_service, &Service::phaseUpdated, this, &DownloadItem::downloadPhaseUpdated);
    connect(m_service, &Service::titleUpdated, this, &DownloadItem::onTitleUpdated);
    connect(m_service, &Service::sizeUpdated, this, &DownloadItem::onSizeUpdated);
    connect(m_service, &Service::downloadStalled, this, &DownloadItem::downloadStalled);
    connect(m_service, &Service::filePath, this, &DownloadItem::onFullPathUpdated);
    connect(m_service, &Service::playlistItemUpdated, this, &DownloadItem::playlistItemUpdated);

    connect(m_restartButton, &QPushButton::clicked, this, &DownloadItem::retryDownload);
    connect(m_discardButton, &QPushButton::clicked, this, &DownloadItem::stopDownload);

    connect(m_service, &Service::thumbnailUrlReceived, this, &DownloadItem::onThumbnailUrlReceived);

    if (config.playlist == false) {
        m_service->fetchThumbnailUrl(config.link);
    }

    m_service->startDownload(config.link, config.downloadLocation, config.format, 
                            config.quality, config.conversion, 
                            config.playlist, config.savePlaylistInFolder,
                            config.saveThumbnail, config.saveSubtitles, 
                            config.forceIPv4, config.cookies, config.cookiesFile, config.embedMetadata, config.customOptions);
}                  
// Service
void DownloadItem::downloadStarted() {
    updateTitleText(tr("Download started"));
    if (m_progressBar->maximum() == 0) {
        m_progressBar->setRange(0, 100);
    }
    m_progressBar->setValue(0);
    m_percentageLabel->setText("0%");
    m_percentageLabel->setVisible(true);
    updateElidedText();
}

void DownloadItem::downloadFinished(int exit) {
    if (m_downloadFinishedState) return;
    m_downloadFinishedState = true;
    m_progressBar->setRange(0, 100);
    m_discardText = tr("Discard download");
    if (exit == 0) {
        m_progressBar->setValue(100);
        if (m_fullTitle == tr("Download started")) {
            if (m_downloadPhase == tr("Already downloaded")) {
                updateTitleText(tr("Already downloaded")); 
            } else {
                updateTitleText(tr("Download finished"));
            }
        }
        
        m_percentageLabel->setVisible(false);
        QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
    } else if (exit == 9) {
        updateTitleText(tr("Download stopped"));
    } else {
        // Fallback title if onError was never called
        if (m_fullTitle == tr("Download started") || m_fullTitle.isEmpty()) {
            updateTitleText(tr("Download failed"));
        }
        showErrorState();
    }
    emit finishedSignal();
}

void DownloadItem::downloadProgress(int percentage) {
    if (percentage >= m_progressBar->value() || (m_progressBar->value() - percentage) > 50) {
        m_progressBar->setValue(percentage);
    }
    m_percentageLabel->setVisible(true);
    m_percentageLabel->setText(QString::number(percentage) + "%");
    updateElidedText();
}

void DownloadItem::onSizeUpdated(QString cleanSize) {
    m_downloadedSize = cleanSize;
    m_sizeLabel->setText(m_downloadedSize);
    m_sizeLabel->setVisible(!m_downloadedSize.isEmpty() && m_restartButton->isHidden());
    updateDetailsVisibility();
}

void DownloadItem::onTitleUpdated(QString title) {
    title.remove(QRegularExpression("\\.f\\d+\\.[a-zA-Z0-9]+$"));
    updateTitleText(title);
}

void DownloadItem::downloadPhaseUpdated(QString phase) {
    m_downloadPhase = phase;
    
    if (phase == tr("Processing...")) {
        m_progressBar->setRange(0, 0);
    } else {
        m_progressBar->setRange(0, 100);
    }
}

void DownloadItem::onError(DownloadError error, QString detail) {
    if (m_lastError == DownloadError::None || (error != DownloadError::Unknown && error != DownloadError::GenericYtdlp)) {
        m_lastError = error;

        switch (error) {
        case DownloadError::CookiesNotFound:
            if (!m_ServiceConfig.cookiesFile.isEmpty()) {
                updateTitleText(tr("Cookies file not found: %1").arg(QFileInfo(m_ServiceConfig.cookiesFile).fileName()));
            } else if (!m_ServiceConfig.cookies.isEmpty()) {
                updateTitleText(tr("Cookies not found for %1").arg(m_ServiceConfig.cookies));
            } else {
                updateTitleText(tr("Cookies not found"));
            }
            m_restartButton->setText(tr("Clear cookies"));
            break;
        case DownloadError::AgeVerification:
            updateTitleText(tr("Sign in to confirm your age"));
            break;
        case DownloadError::Forbidden:
            updateTitleText(tr("Access denied (403)"));
            #if !defined(FLATPAK_BUILD)
                m_restartButton->setText(tr("Update yt-dlp"));
            #endif
            break;
        case DownloadError::NetworkTimeout:
            updateTitleText(tr("Download failed: network timeout"));
            break;
        case DownloadError::ProcessCrashed:
            updateTitleText(tr("Download failed: process crashed"));
            break;
        case DownloadError::ProcessNotFound:
            updateTitleText(tr("yt-dlp not found"));
            #if !defined(FLATPAK_BUILD)
                m_restartButton->setText(tr("Update yt-dlp"));
            #endif
            downloadFinished(1);
            break;
        case DownloadError::InvalidLink:
            updateTitleText(tr("Invalid or unsupported link"));
            break;
        case DownloadError::GenericYtdlp:
        case DownloadError::Unknown:
        default:
            updateTitleText(tr("Download failed"));
            break;
        }
        
    }
    
    if (!detail.isEmpty()) {
        if (!m_playlistStatus.isEmpty()) {
            m_toolTipErrors.append(m_playlistStatus + " ");
        }
        m_toolTipErrors.append(detail + "\n");
        m_infoIcon->setToolTip(m_toolTipErrors);
        m_infoIcon->setVisible(true);
    }
}

void DownloadItem::showErrorState() {
    m_restartButton->setVisible(true);
    #ifdef Q_OS_WIN
    if (m_lastError == DownloadError::Forbidden || m_lastError == DownloadError::ProcessNotFound) {
        if (MainWindow *mainWindow = qobject_cast<MainWindow*>(window())) {
            m_restartButton->setEnabled(!mainWindow->activeDownloads());
        }
    }
    #endif

    m_discardButton->setVisible(true);
    m_sizeLabel->setVisible(false);
    updateDetailsVisibility();
    m_progressBar->setVisible(false);
    m_percentageLabel->setVisible(false);
    QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
}

void DownloadItem::downloadStalled() {
    m_progressBar->setRange(0, 0);
    QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
}

void DownloadItem::stopDownload() {
    if (m_removed) return;
    m_removed = true;
    disconnect(m_service, nullptr, this, nullptr);
    m_service->stopDownload();
    emit removeRequested();
}

// Text changes centralized
void DownloadItem::updateTitleText(const QString &text) {
    m_fullTitle = text;
    updateElidedText();
}

void DownloadItem::setItemHeight(int height) {
    m_itemHeight = qMax(height, 20);
    QMargins m = layout()->contentsMargins();
    int availableHeight = qMax(16, m_itemHeight - m.top() - m.bottom());
    bool twoRowMode = (m_itemHeight >= 35);

    int maxButtonHeight = qMax(16, qMin(availableHeight - 2, 28));
    m_restartButton->setMaximumHeight(maxButtonHeight);
    m_discardButton->setMaximumHeight(maxButtonHeight);
    m_progressBar->setMaximumHeight(availableHeight);

    bool sizeWasVisible = !m_sizeLabel->isHidden();

    if (twoRowMode) {
        if (m_detailsLayout->indexOf(m_sizeLabel) == -1) {
            m_mainLayout->removeWidget(m_sizeLabel);
            m_detailsLayout->insertWidget(0, m_sizeLabel);
            m_sizeLabel->setVisible(sizeWasVisible);
        }
        QFont smallFont = font();
        if (smallFont.pointSizeF() > 0) {
            smallFont.setPointSizeF(qMax(smallFont.pointSizeF() - 1.5, 7.0));
        } else if (smallFont.pixelSize() > 0) {
            smallFont.setPixelSize(qMax(smallFont.pixelSize() - 2, 9));
        }
        m_sizeLabel->setFont(smallFont);
        m_detailsDotLabel->setFont(smallFont);
        m_qualityDotLabel->setFont(smallFont);
        m_qualityLabel->setFont(smallFont);
        m_conversionDotLabel->setFont(smallFont);
        m_conversionLabel->setFont(smallFont);
        QFont boldSmallFont = smallFont;
        boldSmallFont.setBold(true);
        m_formatTextLabel->setFont(boldSmallFont);
    } else {
        if (m_mainLayout->indexOf(m_sizeLabel) == -1) {
            m_detailsLayout->removeWidget(m_sizeLabel);
            int progressIdx = m_mainLayout->indexOf(m_progressBar);
            m_mainLayout->insertWidget(progressIdx, m_sizeLabel);
            m_sizeLabel->setVisible(sizeWasVisible);
        }
        m_sizeLabel->setFont(font());
    }

    updateDetailsVisibility();
    updateThumbnailPixmap();
    updateGeometry();
    QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
}

void DownloadItem::updateDetailsVisibility() {
    bool twoRowMode = (m_itemHeight >= 35);
    bool inErrorState = !m_restartButton->isHidden();

    bool hasSize = !m_sizeLabel->isHidden() && !m_sizeLabel->text().isEmpty();
    bool hasFormatText = !m_formatTextLabel->isHidden() && !m_formatTextLabel->text().isEmpty();
    bool hasQuality = !m_qualityLabel->isHidden() && !m_qualityLabel->text().isEmpty();
    bool hasConversion = !m_conversionLabel->isHidden() && !m_conversionLabel->text().isEmpty();
    m_detailsDotLabel->setVisible(twoRowMode && !inErrorState && hasSize && hasFormatText);
    m_qualityDotLabel->setVisible(twoRowMode && !inErrorState && hasQuality && (hasSize || hasFormatText));
    m_conversionDotLabel->setVisible(twoRowMode && !inErrorState && hasConversion && (hasSize || hasFormatText || hasQuality));

    bool hasDetails = false;
    if (twoRowMode && !inErrorState) {
        for (int i = 0; i < m_detailsLayout->count(); ++i) {
            if (QWidget *w = m_detailsLayout->itemAt(i)->widget()) {
                if (w == m_detailsDotLabel || w == m_qualityDotLabel || w == m_conversionDotLabel) {
                    continue;
                }
                if (!w->isHidden()) {
                    if (auto *lbl = qobject_cast<QLabel*>(w)) {
                        if (!lbl->text().isEmpty()) {
                            hasDetails = true;
                            break;
                        }
                    } else {
                        hasDetails = true;
                        break;
                    }
                }
            }
        }
    }
    m_detailsWidget->setVisible(hasDetails);
}

QSize DownloadItem::sizeHint() const {
    return QSize(0, m_itemHeight);
}

bool DownloadItem::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_titleLabel && event->type() == QEvent::Resize) {
        updateElidedText();
    }
    return QWidget::eventFilter(watched, event);
}

void DownloadItem::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event); 
    updateElidedText();          
}

void DownloadItem::updateElidedText() {
    if (m_fullTitle.isEmpty()) return;
    
    QFontMetrics metrics(m_titleLabel->font());
    int availableWidth = m_titleLabel->contentsRect().width();
    if (availableWidth <= 0) return;

    QString elidedTitle = metrics.elidedText(m_fullTitle, Qt::ElideRight, availableWidth);
    if (m_titleLabel->text() != elidedTitle) {
        m_titleLabel->setText(elidedTitle);
    }
}

// Context menu actions
void DownloadItem::contextMenuEvent(QContextMenuEvent *event) {
    QMenu *menu = new QMenu(this);
    
    menu->setAttribute(Qt::WA_DeleteOnClose);
    
    bool isDarkMode = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    
    QAction *openLocation = menu->addAction(tr("Open file location"));
    QIcon folderIcon = QIcon::fromTheme("document-open-folder");
    if (folderIcon.isNull()) {
        if (isDarkMode) {
            folderIcon = QIcon(":/folder_light.svg");
        } else {
            folderIcon = QIcon(":/folder_dark.svg");
        }
    }
    openLocation->setIcon(folderIcon);

    if (!m_ServiceConfig.saveThumbnail) {
        QAction *saveThumbnailAction = menu->addAction(tr("Save thumbnail..."));
        QIcon saveThumbnailIcon = QIcon::fromTheme(QIcon::ThemeIcon::DocumentSave);
        saveThumbnailAction->setIcon(saveThumbnailIcon);
        saveThumbnailAction->setEnabled(!m_thumbnailUrl.isEmpty());
        connect(saveThumbnailAction, &QAction::triggered, this, &DownloadItem::saveThumbnail);
    }
    
    QAction *cancelAction = menu->addAction(m_discardText);
    cancelAction->setShortcut(QKeySequence::Delete);
    QIcon cancelIcon = QIcon::fromTheme("process-stop");
    #ifdef Q_OS_WIN
    if (cancelIcon.isNull()) {
        if (isDarkMode) {
            cancelIcon = QIcon(":/cancel_light.svg");
        } else {
            cancelIcon = QIcon(":/cancel_dark.svg");
        }
    }
    #endif
    cancelAction->setIcon(cancelIcon); 
    
    QAction *deleteFileAction = nullptr;
    QIcon deleteIcon;
    if (!m_fullFilePath.isEmpty() && m_ServiceConfig.playlist == false) {
        deleteFileAction = menu->addAction(tr("Delete file"));
        deleteIcon = QIcon::fromTheme("edit-delete");
        #ifdef Q_OS_WIN
        if (deleteIcon.isNull()) {
            if (isDarkMode) {
                deleteIcon = QIcon(":/delete_light.svg");
            } else {
                deleteIcon = QIcon(":/delete_dark.svg");
            }
        }
        #endif
        deleteFileAction->setIcon(deleteIcon);
        connect(deleteFileAction, &QAction::triggered, this, &DownloadItem::deleteFile);
    }
    
    connect(cancelAction, &QAction::triggered, this, &DownloadItem::stopDownload);
    if (!m_fullFilePath.isEmpty()) {
        connect(openLocation, &QAction::triggered, this, &DownloadItem::openFileLocation);
    } else {
        connect(openLocation, &QAction::triggered, this, &DownloadItem::openDownloadLocation);
    }
    
    // Asynchronous menu
    menu->popup(event->globalPos());
}

void DownloadItem::retryDownload() {
    #if (defined(Q_OS_LINUX) && !defined(FLATPAK_BUILD)) || defined(Q_OS_WIN)
    if (m_lastError == DownloadError::Forbidden || m_lastError == DownloadError::ProcessNotFound) {
        m_lastError = DownloadError::None;
        m_restartButton->setEnabled(false);
        m_restartButton->setText(tr("Retry"));
        emit updateEngineRequested(this);
        return;
    }
    #endif

    if (m_lastError == DownloadError::CookiesNotFound) {
        emit(clearCookiesRequested(""));
        m_lastError = DownloadError::None;
        m_restartButton->setText(tr("Retry"));
    }
    
    m_restartButton->setText(tr("Retry"));
    m_lastError = DownloadError::None;
    m_downloadFinishedState = false;
    m_toolTipErrors = "";
    m_fullFilePath.clear();
    m_downloadedSize.clear();
    m_sizeLabel->clear();
    m_infoIcon->setVisible(false);
    m_restartButton->setVisible(false);
    m_discardButton->setVisible(false);
    m_sizeLabel->setVisible(false);
    updateDetailsVisibility();
    m_progressBar->setVisible(true);
    m_progressBar->setValue(0);
    m_percentageLabel->setVisible(true);
    
    emit retryRequested(this);
    
    m_service->startDownload(m_ServiceConfig.link, m_ServiceConfig.downloadLocation, m_ServiceConfig.format, 
        m_ServiceConfig.quality, m_ServiceConfig.conversion, 
        m_ServiceConfig.playlist, m_ServiceConfig.savePlaylistInFolder, 
        m_ServiceConfig.saveThumbnail, m_ServiceConfig.saveSubtitles, m_ServiceConfig.forceIPv4, 
        m_ServiceConfig.cookies, m_ServiceConfig.cookiesFile, m_ServiceConfig.embedMetadata, m_ServiceConfig.customOptions);
}

void DownloadItem::onFullPathUpdated(QString fullPath) {
    m_fullFilePath = QDir::cleanPath(fullPath);
    qDebug() << m_fullFilePath;
}

void DownloadItem::openDownloadLocation() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadLocation));
}

void DownloadItem::openFileLocation() {
    #if defined(Q_OS_WIN)
    QString windowsPath = QDir::toNativeSeparators(m_fullFilePath);
    PIDLIST_ABSOLUTE pidl = ILCreateFromPathW(reinterpret_cast<LPCWSTR>(windowsPath.utf16()));
    if (pidl) {
        SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0);
        ILFree(pidl);
    } else {
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadLocation));
    }
    
    #elif defined(Q_OS_LINUX)
    // Check for DBus
    if (QDBusConnection::sessionBus().isConnected()) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            "org.freedesktop.FileManager1",
            "/org/freedesktop/FileManager1",
            "org.freedesktop.FileManager1",
            "ShowItems"
        );
        
        QStringList uris;
        uris << QUrl::fromLocalFile(m_fullFilePath).toString();
        msg << uris << QString("");
        
        QDBusConnection::sessionBus().send(msg);
    } else {
        // If not available
        QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadLocation));
    }
    #else
    // Other
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_downloadLocation));
    #endif
}

void DownloadItem::mouseDoubleClickEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && !m_fullFilePath.isEmpty()) {
        openFileLocation();
        
    }
    QWidget::mouseDoubleClickEvent(event);
}

void DownloadItem::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragStartPosition = event->pos();
    }
    // Continues
    QWidget::mousePressEvent(event);
}

void DownloadItem::mouseMoveEvent(QMouseEvent *event) {
    if (!(event->buttons() & Qt::LeftButton)) {
        return;
    }
    
    if ((event->pos() - m_dragStartPosition).manhattanLength() < QApplication::startDragDistance()) {
        return;
    }
    
    // If download hasn't finished
    if (m_fullFilePath.isEmpty()) {
        return; 
    }
    
    QDrag *drag = new QDrag(this);
    QMimeData *mimeData = new QMimeData;
    
    QList<QUrl> urls;
    urls << QUrl::fromLocalFile(m_fullFilePath);
    mimeData->setUrls(urls);
    
    drag->setMimeData(mimeData);
    
    drag->exec(Qt::CopyAction);
}

void DownloadItem::deleteFile() {
    QString cleanPath = m_fullFilePath.trimmed();
    
    if (!cleanPath.isEmpty()) {
        QFile file(cleanPath);

        if (file.exists()) {
            if (file.moveToTrash()) {
                qDebug() << "File successfully moved to trash:" << cleanPath;
                m_fullFilePath.clear();
                if (!m_removed) {
                    m_removed = true;
                    emit removeRequested();
                }
            } else {
                qDebug() << "Couldn't move to trash, trying hard delete...";
                if (file.remove()) {
                    qDebug() << "File successfully deleted (hard):" << cleanPath;
                    m_fullFilePath.clear();
                    if (!m_removed) {
                        m_removed = true;
                        emit removeRequested();
                    }
                } else {
                    qDebug() << "Error: Couldn't delete file.";
                    updateTitleText(tr("Couldn't delete file"));
                }
            }
        } else {
            qDebug() << "File does not exist.";
            updateTitleText(tr("Couldn't delete file"));
        }
    }
}

void DownloadItem::playlistItemUpdated(QString status) {
    m_playlistStatus = status;
}

void DownloadItem::onThumbnailUrlReceived(const QString &link) {
    if (link.isEmpty()) {
        return;
    }
    
    m_thumbnailUrl = link;
    
    QUrl url(link);
    QNetworkRequest request(url);
    
    QNetworkReply *reply = m_networkManager->get(request);
    
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater(); 
        
        if (reply->error() == QNetworkReply::NoError) {
            
            QByteArray imageData = reply->readAll(); 
            
            QPixmap pixmap;
            if (pixmap.loadFromData(imageData)) {
                m_originalThumbnail = pixmap;
                updateThumbnailPixmap();
                if (m_ServiceConfig.thumbnailVisibility) {
                    m_thumbnailLabel->setVisible(true);
                    m_formatLabel->setVisible(false);
                }
                QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
            }
        } else {
            qDebug() << "Failed downloading thumbnail:" << reply->errorString();
        }
    });
}

void DownloadItem::updateThumbnailPixmap() {
    if (m_originalThumbnail.isNull()) {
        return;
    }
    QMargins m = layout()->contentsMargins();
    int targetHeight = qMax(1, m_itemHeight - m.top() - m.bottom());
    QPixmap scaledPixmap = m_originalThumbnail.scaledToHeight(targetHeight, Qt::SmoothTransformation);
    m_thumbnailLabel->setFixedSize(scaledPixmap.size());
    m_thumbnailLabel->setPixmap(scaledPixmap);
}

void DownloadItem::changeThumbnailVisibility(bool enabled) {
    m_ServiceConfig.thumbnailVisibility = enabled;
    if (!m_thumbnailLabel->pixmap().isNull()) {
        m_thumbnailLabel->setVisible(enabled);
        m_formatLabel->setVisible(!enabled && m_ServiceConfig.format >= 1);
    }
    QTimer::singleShot(0, this, &DownloadItem::updateElidedText);
}

void DownloadItem::updateConfig(const DownloadConfig &config) {
    m_ServiceConfig.cookies = config.cookies;
    m_ServiceConfig.cookiesFile = config.cookiesFile;
    m_ServiceConfig.forceIPv4 = config.forceIPv4;
    m_ServiceConfig.saveThumbnail = config.saveThumbnail && !m_ServiceConfig.playlist;
    m_ServiceConfig.saveSubtitles = config.saveSubtitles;
    m_ServiceConfig.thumbnailVisibility = config.thumbnailVisibility;
    m_ServiceConfig.customOptions = config.customOptions;
    m_ServiceConfig.reconcileCustomOptions();
}

void DownloadItem::updateActiveDownloadsState() {
    #ifdef Q_OS_WIN
    if (m_lastError == DownloadError::Forbidden || m_lastError == DownloadError::ProcessNotFound) {
        if (MainWindow *mainWindow = qobject_cast<MainWindow*>(window())) {
            m_restartButton->setEnabled(!mainWindow->activeDownloads());
        }
    }
    #endif
}

void DownloadItem::onEngineUpdated() {
    m_restartButton->setEnabled(true);
}

void DownloadItem::saveThumbnail() {
    if (m_thumbnailUrl.isEmpty()) {
        return;
    }

    QString defaultName = m_fullTitle;
    if (defaultName.isEmpty() || defaultName == tr("Download started")) {
        defaultName = "thumbnail";
    }
    // Filter characters
    defaultName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");

    // Determine extension from the URL
    QUrl url(m_thumbnailUrl);
    QString urlPath = url.path();
    QString ext = QFileInfo(urlPath).suffix();
    if (ext.isEmpty()) {
        ext = "jpg";
    }

    QString defaultPath = m_downloadLocation + "/" + defaultName + "." + ext;

    QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Save thumbnail"),
        defaultPath,
        tr("Images (*.jpg *.jpeg *.png *.webp);;All files (*)")
    );

    if (filePath.isEmpty()) {
        return;
    }

    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply, filePath]() {
        reply->deleteLater();

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray imageData = reply->readAll();
            QFile file(filePath);
            if (file.open(QIODevice::WriteOnly)) {
                file.write(imageData);
                file.close();
            } else {
                qDebug() << "Failed to save thumbnail:" << file.errorString();
            }
        } else {
            qDebug() << "Failed to download thumbnail:" << reply->errorString();
        }
    });
}
