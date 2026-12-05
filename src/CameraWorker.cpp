#include "CameraWorker.h"
#include <QDebug>

static QImage matToQImage(const cv::Mat &mat)
{
    if (mat.empty())
        return QImage();

    if (mat.type() == CV_8UC3) {
        QImage img(mat.data, mat.cols, mat.rows, int(mat.step), QImage::Format_BGR888);
        return img.copy();                                  // 注意：data 不带括号
    }
    if (mat.type() == CV_8UC1) {
        QImage img(mat.data, mat.cols, mat.rows, int(mat.step), QImage::Format_Grayscale8);
        return img.copy();
    }
    return QImage();
}

CameraWorker::CameraWorker(QObject *parent) : QObject(parent) {}   // QObject 别拼错

CameraWorker::~CameraWorker()
{
    if (m_cap.isOpened())
        m_cap.release();
}

void CameraWorker::start()
{
    // 第一件事：创建定时器（只创建一次）
    if (!m_timer) {
        m_timer = new QTimer(this);
        connect(m_timer, &QTimer::timeout, this, &CameraWorker::tick);
    }

    // 第二件事：打开摄像头（只打开一次）
    if (!m_cap.isOpened()) {
        if (!m_cap.open(0, cv::CAP_DSHOW))
            m_cap.open(0, cv::CAP_MSMF);
        if (!m_cap.isOpened()) {
            emit log("摄像头打开失败");
            return;
        }
        m_cap.set(cv::CAP_PROP_FRAME_WIDTH, 1280);
        m_cap.set(cv::CAP_PROP_FRAME_HEIGHT, 720);
        emit log(QString("已打开 %1x%2")
                     .arg(int(m_cap.get(cv::CAP_PROP_FRAME_WIDTH)))
                     .arg(int(m_cap.get(cv::CAP_PROP_FRAME_HEIGHT))));
    }

    m_frames = 0;
    m_clock.restart();
    m_timer->start(1);
    emit log("开始采集");
}

void CameraWorker::stop()
{
    if (m_timer)
        m_timer->stop();
    emit log("已暂停");
}

void CameraWorker::setMode(int mode)        { m_mode.store(mode); }
void CameraWorker::setThreshold(int value)  { m_threshold.store(value); }

void CameraWorker::tick()
{
    cv::Mat frame;
    if (!m_cap.read(frame) || frame.empty())
        return;

    const cv::Mat shown = process(frame);        // 名字对齐
    emit frameReady(matToQImage(shown));

    ++m_frames;
    const qint64 ms = m_clock.elapsed();
    if (ms >= 500) {
        emit stats(m_frames * 1000.0 / ms, frame.cols, frame.rows);
        m_frames = 0;
        m_clock.restart();
    }
}

cv::Mat CameraWorker::process(const cv::Mat &bgr)
{
    const int mode = m_mode.load();
    if (mode == 0)
        return bgr;

    cv::Mat gray;
    cv::cvtColor(bgr, gray, cv::COLOR_BGR2GRAY);

    switch (mode) {
    case 1:
        return gray;

    case 2: {                                    // 二值化
        cv::Mat binary;                          // ← 声明成 binary，就用 binary
        const int t = m_threshold.load();
        cv::threshold(gray, binary, t, 255, cv::THRESH_BINARY);
        return binary;
    }
    case 3: {                                    // Canny
        cv::Mat edges;
        const int t = m_threshold.load();
        cv::Canny(gray, edges, t, t * 2);
        return edges;
    }
    case 4:{        //形态学开运算
        cv::Mat binary;
        cv::threshold(gray,binary,127,255,cv::THRESH_BINARY);
        cv::Mat kernel=cv::getStructuringElement(cv::MORPH_RECT,cv::Size(5,5));
        cv::Mat opened;
        cv::morphologyEx(binary,opened,cv::MORPH_OPEN,kernel);
        return opened;
    }

    case 5:{
        cv::Mat hsv,mask1,mask2,mask;
        cv::cvtColor(bgr,hsv,cv::COLOR_BGR2HSV);
        cv::inRange(hsv,cv::Scalar(0,120,70),cv::Scalar(10,255,255),mask1);
        cv::inRange(hsv,cv::Scalar(170,120,70),cv::Scalar(180,255,255),mask2);
        cv::bitwise_or(mask1,mask2,mask);
        return mask;
        }
    }
    return bgr;
}