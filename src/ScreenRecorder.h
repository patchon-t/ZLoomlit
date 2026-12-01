#pragma once

#include <QObject>
#include <QRect>
#include <QString>
#include <QStringList>

class QProcess;

// Screen recorder backed by ffmpeg (x11grab on X11).
class ScreenRecorder : public QObject
{
    Q_OBJECT
public:
    explicit ScreenRecorder(QObject *parent = nullptr);
    ~ScreenRecorder() override;

    bool isRecording() const;
    QString currentOutputPath() const { return m_outputPath; }

    bool startRecording(const QRect &screenGeometry, const QString &outputPath = QString());
    void stopRecording();

    // Pure helpers (unit-testable).
    static QString defaultOutputPath();
    static QStringList buildX11FfmpegArgs(const QRect &geometry,
                                           const QString &display,
                                           const QString &outputPath,
                                           int fps = 30);

signals:
    void recordingStarted(const QString &outputPath);
    void recordingStopped(const QString &outputPath);
    void recordingError(const QString &message);

private:
    QProcess *m_process = nullptr;
    QString m_outputPath;
    bool m_stopping = false;
};
