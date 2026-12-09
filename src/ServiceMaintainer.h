/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#pragma once
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QString>
#include <QStandardPaths>
#include <QProcess>
#include <QPointer>

class ServiceMaintainer : public QObject {
  Q_OBJECT

public:
  ServiceMaintainer(QObject *parent = nullptr);
  ~ServiceMaintainer() override;
  bool exists();
  void getService(bool nightly);
  void fetchVersion();
  static QString getServiceLocation();

private:
  QNetworkAccessManager *networkManager;
  QNetworkReply *currentReply = nullptr;
  QFile *downloadFile = nullptr;
  QPointer<QProcess> versionProcess;
  
  QString serviceDirectory;
  QString serviceFile;

private slots:
  void onDownloadFinished();
signals:
  void started();
  void finished(int exit);
  void versionReady(const QString &version);
};