/*
    SPDX-FileCopyrightText: 2026 Máximo Pardo
    SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "About.h"
#include "ServiceMaintainer.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QDesktopServices>
#include <QUrl>
#include <QMessageBox>

About::About(QWidget *parent) : QDialog(parent) {
    this->setWindowTitle(tr("About Phoca") + " " + PROJECT_VERSION);
    this->resize(300, 300);

    layout = new QVBoxLayout(this);
    sourceLayout = new QHBoxLayout(); 
    
    layout->setAlignment(Qt::AlignCenter);

    QLabel *icon = new QLabel(this);
    QPixmap imagen(":/phoca.png");
    icon->setPixmap(imagen.scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    icon->setAlignment(Qt::AlignCenter);

    QLabel *title = new QLabel("<h2>Phoca</h2>", this);
    title->setAlignment(Qt::AlignCenter);

    QLabel *description = new QLabel(tr("Download any video/audio through yt-dlp."), this);
    description->setAlignment(Qt::AlignCenter);

    QLabel *engineVersion = new QLabel(tr("yt-dlp: ..."), this);
    engineVersion->setAlignment(Qt::AlignCenter);

    ServiceMaintainer *maintainer = new ServiceMaintainer(this);
    connect(maintainer, &ServiceMaintainer::versionReady, this, [engineVersion](const QString &version) {
        if (!version.isEmpty()) {
            engineVersion->setText(QString("yt-dlp %1").arg(version));
        } else {
            engineVersion->setText(tr("yt-dlp: not installed"));
        }
    });
    maintainer->fetchVersion();

    QLabel *author = new QLabel("<br><b>Máximo Pardo</b>", this);
    author->setAlignment(Qt::AlignCenter);

    QPushButton *repoButton = new QPushButton(tr("Source on GitHub"), this);
    QPushButton *licensesButton = new QPushButton(tr("Licenses"), this);
    layout->addStretch();
    layout->addWidget(icon);
    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(description);
    layout->addStretch();
    layout->addWidget(engineVersion);
    layout->addWidget(author);
    layout->addStretch();
    sourceLayout->addWidget(repoButton);
    sourceLayout->addWidget(licensesButton);
    layout->addLayout(sourceLayout);

    connect(repoButton, &QPushButton::clicked, this, []() {
        QDesktopServices::openUrl(QUrl("https://github.com/maxipardo/Phoca"));
    });
    
    connect(licensesButton, &QPushButton::clicked, this, [this]() {
        QMessageBox::about(this, tr("Licenses"), 
            tr("© 2026 Máximo Pardo <br><br>"
            "This application comes with absolutely no warranty. See the <a href='https://www.gnu.org/licenses/gpl-3.0.html'>GNU General Public License, version 3 or later</a> for details. <br><br>"
            "<b><a href='https://github.com/yt-dlp/yt-dlp/blob/master/LICENSE'>yt-dlp</a>: </b>Unlicense<br>"
            "<b><a href='https://ffmpeg.org/legal.html'>FFmpeg & FFprobe</a>: </b> GPL 2, LGPL 2.1 and more<br>"
            "<b><a href='https://github.com/denoland/deno/blob/main/LICENSE.md'>Deno</a>: </b>MIT License<br><br>"
            "<i>Source code and license details are available on their official repositories.</i>"));
    });
}