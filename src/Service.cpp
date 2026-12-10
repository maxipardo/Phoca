/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "Service.h"
#include "ServiceMaintainer.h"
#include "SponsorBlock.h"
#include <QJsonDocument>
#include <QJsonArray>
#include <QStringDecoder>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

static QString decodeProcessLine(const QByteArray &raw) {
#ifdef Q_OS_WIN
    if (raw.isEmpty()) {
        return QString();
    }
    QStringDecoder utf8Decoder(QStringDecoder::Utf8);
    QString decoded = utf8Decoder(raw);
    if (!utf8Decoder.hasError()) {
        return decoded;
    }
    int rawLen = static_cast<int>(raw.size());
    int wideLen = MultiByteToWideChar(CP_ACP, 0, raw.constData(), rawLen, nullptr, 0);
    if (wideLen > 0) {
        QString result(wideLen, Qt::Uninitialized);
        MultiByteToWideChar(CP_ACP, 0, raw.constData(), rawLen, reinterpret_cast<LPWSTR>(result.data()), wideLen);
        return result;
    }
#endif
    return QString::fromUtf8(raw);
}

static QString decodeJsonString(const QString &jsonToken) {
    QJsonParseError err;
    QByteArray wrapped = "[" + jsonToken.toUtf8() + "]";
    QJsonDocument doc = QJsonDocument::fromJson(wrapped, &err);
    if (err.error == QJsonParseError::NoError && doc.isArray() && !doc.array().isEmpty() && doc.array().at(0).isString()) {
        return doc.array().at(0).toString();
    }
    return QString();
}

Service::Service(QObject *parent) : QObject(parent) {
    downloadProcess = new QProcess(this);

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PYTHONUTF8", "1");
    env.insert("PYTHONIOENCODING", "utf-8");
    downloadProcess->setProcessEnvironment(env);

    downloadProcess->setProcessChannelMode(QProcess::MergedChannels);

    /* Stall timer */
    stallTimer = new QTimer(this);
    stallTimer->setInterval(5000); // 5 s
    stallTimer->setSingleShot(true);
    connect(stallTimer, &QTimer::timeout, this, &Service::onStallTimeout);

    killTimer = new QTimer(this);
    killTimer->setInterval(25000); // 25 s
    killTimer->setSingleShot(true);
    connect(killTimer, &QTimer::timeout, this, &Service::onKillTimeout);

    /* Connections */
    connect(downloadProcess, &QProcess::started, this, &Service::downloadStarted);
    connect(downloadProcess, &QProcess::finished, this, &Service::onProcessFinish);
    connect(downloadProcess, &QProcess::errorOccurred, this, &Service::downloadFailed);
    
    connect(downloadProcess, &QProcess::readyReadStandardOutput, this, &Service::readOutput);
}

Service::~Service() {
    stallTimer->stop();
    killTimer->stop();
    if (downloadProcess && downloadProcess->state() == QProcess::Running) {
        downloadProcess->kill();
        downloadProcess->waitForFinished(500);
    }
    if (thumbProcess && thumbProcess->state() == QProcess::Running) {
        thumbProcess->kill();
        thumbProcess->waitForFinished(500);
    }
}

void Service::startDownload(const QString &link, const QString &location, int format, const QString &quality, const QString &conversion, bool playlist, bool savePlaylistInFolder, bool saveThumbnail, bool saveSubtitles, bool forceIPv4, const QString &cookies, const QString &cookiesFile, bool embedMetadata, const QString &customOptions) {
    QString executable = ServiceMaintainer::getServiceLocation();
    QStringList arguments;
    QString outputPath;
    playlistStatus = "";
    
    if (playlist) {
        arguments << "--yes-playlist";
        if (savePlaylistInFolder) {
            outputPath = location + "/%(playlist_title)s/%(playlist_index)s - %(title)s.%(ext)s";
        } else {
            outputPath = location + "/%(title)s.%(ext)s";
        }
    } else {
        arguments << "--no-playlist";
        outputPath = location + "/%(title)s.%(ext)s";
    }

    if (saveThumbnail) {
        arguments << "--write-thumbnail";
    }

    // Print title and file paths as ASCII-safe JSON strings
    arguments << "--no-quiet";
    arguments << "--print" << "pre_process:PHOCATITLE:%(title)j";
    arguments << "--print" << "video:PHOCAPATH:%(filename)j";
    arguments << "--print" << "after_move:FINALPATH:%(filepath,_filename|)j";
    arguments << "--no-simulate";

    arguments << "--newline" << "--no-colors" << "-o" << outputPath;

    // PATH flatpak or .deb
    QString ffmpegPath = QStandardPaths::findExecutable("ffmpeg");
    
    // Windows, AppImage, binary
    if (ffmpegPath.isEmpty()) {
        QString appPath = QCoreApplication::applicationDirPath();
        ffmpegPath = QStandardPaths::findExecutable("ffmpeg", QStringList() << appPath + "/bin");
    }

    if (!ffmpegPath.isEmpty()) {
        arguments << "--ffmpeg-location" << ffmpegPath; 
    }

    QString videoFilter = "bv*"; 
    QString audioFilter = "ba*";
    
    if (quality != "0" && !quality.isEmpty()) {
        if (format == 0 || format == 1) { // Both, video
            QString height = quality;
            height.remove("p");
            videoFilter = "bv*[height<=" + height + "]";
        } else if (format == 2) {
            QString bitrate = quality;
            bitrate.remove(" Kbps");
            audioFilter = "ba*[abr<=?" + bitrate + "]";

            // Best audio below or equal bitrate, if not known one below, if not found (any) downloads best audio ba*
        }
    }

    switch (format) {
        case 0: // both
            arguments << "-f" << videoFilter + "+ba/b";
            break;
            
        case 1: // video only
            arguments << "-f" << videoFilter;
            break;
            
        case 2: // audio only
            arguments << "-x"; 
            
            arguments << "-f" << audioFilter;

            if (conversion != "0" && !conversion.isEmpty()) {
                QString targetFormat = conversion;
                targetFormat.remove(".");
                
                arguments << "--audio-format" << targetFormat;
            }
            break;
    }

    if (conversion != "0" && !conversion.isEmpty() && format != 2) {
        
        QString targetFormat = conversion;
        targetFormat.remove("."); 

        arguments << "--merge-output-format" << targetFormat;
        arguments << "--remux-video" << targetFormat;
    }

    if (saveSubtitles == true) {
        arguments << "--write-subs";
    }

    if (forceIPv4 == true) {
        arguments << "-4";
    }

    if (!cookiesFile.isEmpty()) {
        arguments << "--cookies" << cookiesFile;
    } else if (!cookies.isEmpty()) {
        arguments << "--cookies-from-browser" << cookies;
    }
    
    if (embedMetadata) {
        arguments << "--embed-metadata" << "--embed-thumbnail";
    }

    QStringList sponsorCategories = SponsorBlock::selectedCategories();
    if (!sponsorCategories.isEmpty()) {
        QString action = SponsorBlock::selectedAction();
        QString flag = (action == "mark") ? "--sponsorblock-mark" : "--sponsorblock-remove";
        arguments << flag << sponsorCategories.join(",");
    }

#ifdef Q_OS_WIN
    arguments << "--windows-filenames";
#endif

    if (!customOptions.isEmpty()) {
        arguments << QProcess::splitCommand(customOptions);
    }

    arguments << link;
    
    currentPartFile.clear();
    pendingFilePath.clear();
    lastReportedPath.clear();
    usingCookies = (!cookies.isEmpty() || !cookiesFile.isEmpty());
    hasJsonTitle = false;
    partCounter = 0;
    savedSizeMiB = 0.0;
    currentPartMiB = 0.0;
    stallEmitted = false;
    killedByTimeout = false;
    processingPhase = false;

    qDebug() << "Starting yt-dlp download with command: " << arguments;
    downloadProcess->start(executable, arguments);
    stallTimer->start();
    killTimer->start();
}

void Service::readOutput() {
    static const QRegularExpression regexDestination("^\\[download\\] Destination:\\s+(.+)$");
    static const QRegularExpression regexAlready("^\\[download\\]\\s+(.+)\\s+has already been downloaded");
    static const QRegularExpression regexProgress("^\\[download\\]\\s+(\\d+\\.?\\d*)%(?:\\s+of\\s+~?\\s*([0-9.]+)([a-zA-Z]+))?");
    static const QRegularExpression regexTitle("^(.+?)(?:\\.f[a-zA-Z0-9\\-]+)?\\.\\w+$");
    static const QRegularExpression regexPlaylist("^\\[download\\] Downloading (?:video|item) (\\d+) of (\\d+)");
    static const QRegularExpression regexJsonTitle("^PHOCATITLE:(.+)$");
    static const QRegularExpression regexJsonPath("^PHOCAPATH:(.+)$");
    static const QRegularExpression finalPath("^FINALPATH:(.+)$");

    while (downloadProcess->canReadLine()) {
        QString line = decodeProcessLine(downloadProcess->readLine()).trimmed();

        resetStallTimer();

        QRegularExpressionMatch matchJsonTitle = regexJsonTitle.match(line);
        if (matchJsonTitle.hasMatch()) {
            QString decodedTitle = decodeJsonString(matchJsonTitle.captured(1).trimmed());
            if (!decodedTitle.isEmpty()) {
                if (!playlistStatus.isEmpty()) {
                    decodedTitle = QString("%1 %2").arg(playlistStatus, decodedTitle);
                }
                hasJsonTitle = true;
                emit titleUpdated(decodedTitle);
            }
            continue;
        }

        QRegularExpressionMatch matchJsonPath = regexJsonPath.match(line);
        if (matchJsonPath.hasMatch()) {
            QString decodedPath = decodeJsonString(matchJsonPath.captured(1).trimmed());
            if (!decodedPath.isEmpty()) {
                pendingFilePath = decodedPath;
            }
            continue;
        }

        if (line.startsWith("ERROR:")) {
            qDebug() << "yt-dlp [ERROR]:" << line;

            DownloadError errorType = DownloadError::GenericYtdlp;
            if (usingCookies && ((line.contains("could not find") && line.contains("cookies")) || line.contains("unsupported platform"))) {
                errorType = DownloadError::CookiesNotFound;
            } else if (line.contains("Forbidden") || line.contains("403")) {
                errorType = DownloadError::Forbidden;
            } else if (line.contains("Sign in to confirm your age")) {
                errorType = DownloadError::AgeVerification;
            } else if (line.contains("Unsupported URL") || line.contains("is not a valid URL") || line.contains("Unsupported link")) {
                errorType = DownloadError::InvalidLink;
            }

            emit errorOccurred(errorType, line);
            continue;
        }
        
        QRegularExpressionMatch matchAlready = regexAlready.match(line);
        if (matchAlready.hasMatch()) {
            QString fullPath = !pendingFilePath.isEmpty() ? pendingFilePath : matchAlready.captured(1);

            lastReportedPath = fullPath;
            emit filePath(fullPath);

            if (!hasJsonTitle) {
                QString fileName = QFileInfo(fullPath).fileName();
                
                QRegularExpressionMatch matchTitle = regexTitle.match(fileName);
                QString cleanTitle;
                
                if (matchTitle.hasMatch()) {
                    cleanTitle = matchTitle.captured(1);
                } else {
                    cleanTitle = fileName;
                }

                cleanTitle.remove(QRegularExpression("^\\d+\\s*-\\s*"));

                if (!playlistStatus.isEmpty()) {
                    cleanTitle = QString("%1 %2").arg(playlistStatus, cleanTitle);
                }
                
                emit titleUpdated(cleanTitle);
            }
            emit phaseUpdated(tr("Already downloaded"));
            continue;
        }

        // Format (1/50)
        QRegularExpressionMatch matchPlaylist = regexPlaylist.match(line);
        if (matchPlaylist.hasMatch()) {
            QString current = matchPlaylist.captured(1);
            QString total = matchPlaylist.captured(2);
            playlistStatus = QString("(%1/%2)").arg(current, total);
            
            emit playlistItemUpdated(playlistStatus);

            hasJsonTitle = false;
            pendingFilePath.clear();
            partCounter = 0;
            continue;
        }

        QRegularExpressionMatch matchDestination = regexDestination.match(line);
        if (matchDestination.hasMatch()) {
            processingPhase = false;
            savedSizeMiB += currentPartMiB;
            currentPartMiB = 0.0;
            partCounter++;

            QString fullPath = matchDestination.captured(1);
            currentPartFile = fullPath;

            if (!hasJsonTitle) {
                QString fileName = QFileInfo(fullPath).fileName();
                
                QRegularExpressionMatch matchTitle = regexTitle.match(fileName);
                QString cleanTitle;
                
                if (matchTitle.hasMatch()) {
                    cleanTitle = matchTitle.captured(1);
                } else {
                    cleanTitle = fileName;
                }

                cleanTitle.remove(QRegularExpression("^\\d+\\s*-\\s*"));

                if (!playlistStatus.isEmpty()) {
                    cleanTitle = QString("%1 %2").arg(playlistStatus, cleanTitle);
                }
                
                emit titleUpdated(cleanTitle);
            }
            
            if (partCounter == 1) {
                emit phaseUpdated(tr("Downloading..."));
            } else if (partCounter > 1) {
                emit phaseUpdated(tr("Downloading audio..."));
            }
            continue;
        }
        
        QRegularExpressionMatch matchProgress = regexProgress.match(line);
        if (matchProgress.hasMatch()) {
            QString textNumber = matchProgress.captured(1);
            int percentage = qRound(textNumber.toDouble());
            
            bool isAudioPart = (partCounter > 1);
            QString currentPhase = isAudioPart ? tr("Downloading audio...") : tr("Downloading...");
            
            if (!matchProgress.captured(2).isEmpty()) {
                double totalSize = matchProgress.captured(2).toDouble();
                QString unit = matchProgress.captured(3); 

                double sizeInMiB = totalSize;
                if (unit == "B") sizeInMiB /= (1024.0 * 1024.0);
                else if (unit == "KiB") sizeInMiB /= 1024.0;
                else if (unit == "KB" || unit == "kB") sizeInMiB = (totalSize * 1000.0) / (1024.0 * 1024.0);
                else if (unit == "MB") sizeInMiB = (totalSize * 1000.0 * 1000.0) / (1024.0 * 1024.0);
                else if (unit == "GiB") sizeInMiB *= 1024.0;
                else if (unit == "GB") sizeInMiB = (totalSize * 1000.0 * 1000.0 * 1000.0) / (1024.0 * 1024.0);
                else if (unit == "TiB") sizeInMiB *= 1024.0 * 1024.0;
                else if (unit == "TB") sizeInMiB = (totalSize * 1000.0 * 1000.0 * 1000.0 * 1000.0) / (1024.0 * 1024.0);
                currentPartMiB = sizeInMiB;
                
                double downloaded = (textNumber.toDouble() / 100.0) * totalSize;
                
                QString strDownloaded = QString::number(downloaded, 'f', 2);
                QString strTotal = matchProgress.captured(2); 
                
                QString statsText = QString("(%1 %2 / %3 %2)").arg(strDownloaded, unit, strTotal);
                emit phaseUpdated(currentPhase + " " + statsText);
                
                emit sizeUpdated(strDownloaded + " " + unit);
                
            } else {
                emit phaseUpdated(currentPhase);
            }
            
            emit percentageUpdated(percentage);
            
            if (percentage == 100) {
                processingPhase = true;
                emit phaseUpdated(tr("Processing..."));
                stallTimer->stop();
                killTimer->stop();
            }
            continue;
        }

        QRegularExpressionMatch matchFinalPath = finalPath.match(line);
        if (matchFinalPath.hasMatch()) {
            QString rawToken = matchFinalPath.captured(1).trimmed();
            QString fullPath = decodeJsonString(rawToken);
            if (fullPath.isEmpty() && !rawToken.isEmpty() && rawToken != "null" && !rawToken.startsWith('"')) {
                fullPath = rawToken;
            }
            if (!fullPath.isEmpty()) {
                lastReportedPath = fullPath;
                emit filePath(fullPath);
            }
            continue;
        }
    }
}

void Service::onProcessFinish(int exitCode, QProcess::ExitStatus status) {
    stallTimer->stop();
    killTimer->stop();

    // Drain any remaining buffered output
    readOutput();

    if (killedByTimeout) {
        emit errorOccurred(DownloadError::NetworkTimeout, tr("Download killed after network timeout"));
        emit downloadFinished(-2);
        return;
    }

    if (status == QProcess::CrashExit) {
        emit errorOccurred(DownloadError::ProcessCrashed, tr("yt-dlp process crashed"));
        emit downloadFinished(-1);
        return;
    }

    if (exitCode == 0) {
        currentPartFile.clear();
        pendingFilePath.clear();
        double totalMiB = savedSizeMiB + currentPartMiB;
        if (totalMiB <= 0.0 && !lastReportedPath.isEmpty()) {
            QFileInfo fi(lastReportedPath);
            if (fi.exists()) {
                totalMiB = fi.size() / (1024.0 * 1024.0);
            }
        }
        if (totalMiB > 0.0) {
            QString sizeStr;
            if (totalMiB >= 1024.0) {
                sizeStr = QString::number(totalMiB / 1024.0, 'f', 2) + " GiB";
            } else if (totalMiB < 1.0) {
                sizeStr = QString::number(totalMiB * 1024.0, 'f', 2) + " KiB";
            } else {
                sizeStr = QString::number(totalMiB, 'f', 2) + " MiB";
            }
            emit sizeUpdated(sizeStr);
        }
        emit downloadFinished(0);
    } else {
        emit errorOccurred(DownloadError::Unknown, tr("yt-dlp exited with code %1").arg(exitCode));
        emit downloadFinished(exitCode);
    }
}

void Service::downloadFailed(QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) {
        emit errorOccurred(DownloadError::ProcessNotFound, tr("Couldn't find yt-dlp"));
    } else {
        emit errorOccurred(DownloadError::Unknown, tr("Process error: %1").arg(error));
    }
}

void Service::stopDownload() {
    stallTimer->stop();
    killTimer->stop();
    if (downloadProcess->state() == QProcess::Running) {
        downloadProcess->terminate();
        if (!downloadProcess->waitForFinished(500)) {
            downloadProcess->kill();
            downloadProcess->waitForFinished(500);
        }
    }

    if (thumbProcess && thumbProcess->state() == QProcess::Running) {
        thumbProcess->kill();
        thumbProcess->waitForFinished(500);
    }

    QStringList trash;
    if (!currentPartFile.isEmpty()) {
        trash << currentPartFile
              << currentPartFile + ".part"
              << currentPartFile + ".ytdl";
    }
    if (!pendingFilePath.isEmpty() && pendingFilePath != currentPartFile) {
        trash << pendingFilePath + ".part"
              << pendingFilePath + ".ytdl";
    }

    for (const QString &archivo : trash) {
        if (QFile::exists(archivo)) {
            QFile::remove(archivo);
            qDebug() << "Deleted temporal files:" << archivo;
        }
    }
}

void Service::resetStallTimer() {
    if (processingPhase) return;
    stallEmitted = false;
    stallTimer->start(); // restart
    killTimer->start();
}

void Service::onStallTimeout() {
    if (!stallEmitted && downloadProcess->state() == QProcess::Running) {
        stallEmitted = true;
        emit downloadStalled();
    }
}

void Service::onKillTimeout() {
    if (downloadProcess->state() == QProcess::Running) {
        killedByTimeout = true;
        downloadProcess->kill();
    }
}

void Service::fetchThumbnailUrl(const QString &link) {
    if (thumbProcess && thumbProcess->state() == QProcess::Running) {
        thumbProcess->kill();
        thumbProcess->waitForFinished(500);
    }
    QString executable = ServiceMaintainer::getServiceLocation();
    QProcess *proc = new QProcess(this);
    thumbProcess = proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PYTHONUTF8", "1");
    env.insert("PYTHONIOENCODING", "utf-8");
    proc->setProcessEnvironment(env);
    
    QStringList args;
    args << "--no-download" << "--no-playlist" << "--print" << "thumbnail" << link;

    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), 
            this, [this, proc](int exitCode, QProcess::ExitStatus exitStatus) {
        
        if (exitCode == 0 && exitStatus == QProcess::NormalExit) {
            QString url = QString::fromUtf8(proc->readAllStandardOutput()).trimmed();
            qDebug() << "THUMBNAIL: " << url;
            if (!url.isEmpty()) {
                emit thumbnailUrlReceived(url);
            }
        }
        
        proc->deleteLater();
    });

    proc->start(executable, args); 
}