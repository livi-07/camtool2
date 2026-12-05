#ifndef CAMERAWORKER_H
#define CAMERAWORKER_H

#include <QObject>
#include <QImage>
#include <QElapsedTimer>
#include <QTimer>
#include <atomic>
#include <opencv2/opencv.hpp>

class CameraWorker : public QObject
{
    Q_OBJECT
public:
    explicit CameraWorker(QObject *parent = nullptr);
    ~CameraWorker() override;

public slots:
    void start();
    void stop();
    void setMode(int mode);
    void setThreshold(int value);

signals:                                  // ← 你漏了这一段
    void frameReady(const QImage &image);
    void stats(double fps, int width, int height);
    void log(const QString &text);

private slots:
    void tick();                          // ← 你漏了这个声明

private:
    cv::Mat process(const cv::Mat &bgr);  // ← 名字要和 .cpp 一致

    cv::VideoCapture m_cap;
    QTimer *m_timer = nullptr;
    std::atomic<int> m_mode{0};
    std::atomic<int> m_threshold{100};
    qint64 m_frames = 0;
    QElapsedTimer m_clock;
};

#endif // CAMERAWORKER_H