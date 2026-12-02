#include "ScreenRecorder.h"

#include <QDateTime>
#include <QDir>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>

ScreenRecorder::ScreenRecorder(QObject *parent) : QObject(parent) {}

ScreenRecorder::~ScreenRecorder()
{
    if (isRecording()) {
        stopRecording();
    }
}

bool ScreenRecorder::isRecording() const
{
    return m_process && m_process->state() != QProcess::NotRunning;
}

QString ScreenRecorder::defaultOutputPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
    if (dir.isEmpty()) {
        dir = QDir::homePath();
    }
    QDir().mkpath(dir);
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    return QDir(dir).filePath(QStringLiteral("ZLoomlit_%1.mp4").arg(stamp));
}

QStringList ScreenRecorder::buildX11FfmpegArgs(const QRect &geometry,
                                                const QString &display,
                                                const QString &outputPath,
                                                int fps)
{
    // libx264 + yuv420p requires even dimensions.
    const int evenW = std::max(2, geometry.width() & ~1);
    const int evenH = std::max(2, geometry.height() & ~1);
    const QString disp = display.isEmpty() ? QStringLiteral(":0.0") : display;

    return {
        QStringLiteral("-y"),
        QStringLiteral("-f"), QStringLiteral("x11grab"),
        QStringLiteral("-framerate"), QString::number(std::max(1, fps)),
        QStringLiteral("-video_size"), QStringLiteral("%1x%2").arg(evenW).arg(evenH),
        QStringLiteral("-i"), QStringLiteral("%1+%2,%3").arg(disp).arg(geometry.x()).arg(geometry.y()),
        QStringLiteral("-c:v"), QStringLiteral("libx264"),
        QStringLiteral("-preset"), QStringLiteral("ultrafast"),
        QStringLiteral("-pix_fmt"), QStringLiteral("yuv420p"),
        outputPath
    };
}

bool ScreenRecorder::startRecording(const QRect &screenGeometry, const QString &outputPath)
{
    if (isRecording()) {
        return false;
    }

    const QString ffmpeg = QStandardPaths::findExecutable(QStringLiteral("ffmpeg"));
    if (ffmpeg.isEmpty()) {
        emit recordingError(tr("ffmpeg executable not found in PATH."));
        return false;
    }

    m_outputPath = outputPath.isEmpty() ? defaultOutputPath() : outputPath;
    m_stopping = false;

    const QString display = qEnvironmentVariable("DISPLAY", QStringLiteral(":0.0"));
    const QStringList args = buildX11FfmpegArgs(screenGeometry, display, m_outputPath);

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);

    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus) {
                const QString path = m_outputPath;
                const bool wasStopping = m_stopping;
                m_process->deleteLater();
                m_process = nullptr;
                m_stopping = false;
                if (wasStopping || exitCode == 0) {
                    emit recordingStopped(path);
                } else {
                    emit recordingError(tr("ffmpeg exited with code %1.").arg(exitCode));
                }
            });

    m_process->start(ffmpeg, args);
    if (!m_process->waitForStarted(3000)) {
        m_process->deleteLater();
        m_process = nullptr;
        emit recordingError(tr("Failed to start ffmpeg."));
        return false;
    }

    emit recordingStarted(m_outputPath);
    return true;
}

void ScreenRecorder::stopRecording()
{
    if (!isRecording()) {
        return;
    }
    m_stopping = true;
    m_process->write("q\n");
    m_process->closeWriteChannel();
    if (!m_process->waitForFinished(3000)) {
        m_process->terminate();
        if (!m_process->waitForFinished(1500)) {
            m_process->kill();
            m_process->waitForFinished(1000);
        }
    }
}
