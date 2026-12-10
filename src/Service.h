/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include "DownloadError.h"
#include <QObject>
#include <QProcess>
#include <QDir>
#include <QString>
#include <QStringList>
#include <QRegularExpression>
#include <QFileInfo>
#include <QCoreApplication>
#include <QTimer>
#include <QPointer>

class Service : public QObject {
Q_OBJECT
public:
    explicit Service(QObject *parent = nullptr);
    ~Service() override;
    void startDownload(const QString &link, const QString &location, int format, const QString &quality, const QString &conversion, bool playlist, bool savePlaylistInFolder, bool saveThumbnail, bool saveSubtitles, bool forceIPv4, const QString &cookies, const QString &cookiesFile, bool embedMetadata, const QString &customOptions);
    void stopDownload();
    void fetchThumbnailUrl(const QString &link);
private:
    QProcess *downloadProcess;
    QPointer<QProcess> thumbProcess;
    QTimer *stallTimer;
    QTimer *killTimer;
    int partCounter;
    QString playlistStatus;
    double savedSizeMiB = 0.0;
    double currentPartMiB = 0.0;
    bool stallEmitted = false;
    bool killedByTimeout = false;
    bool processingPhase = false;
    bool usingCookies = false;
    bool hasJsonTitle = false;
    QString currentPartFile;
    QString pendingFilePath;
    QString lastReportedPath;

    void resetStallTimer();
private slots:
    void onProcessFinish(int exitCode, QProcess::ExitStatus status);
    void downloadFailed(QProcess::ProcessError error);
    void readOutput();
    void onStallTimeout();
    void onKillTimeout();
signals:
    void titleUpdated(QString title);
    void downloadStarted();
    void downloadFinished(int exit);
    void errorOccurred(DownloadError error, QString detail);
    void percentageUpdated(int percentage);
    void phaseUpdated(QString phase);
    void sizeUpdated(QString size);
    void downloadStalled();
    void filePath(QString fullPath);
    void playlistItemUpdated(QString status);
    void thumbnailUrlReceived(QString url);
};