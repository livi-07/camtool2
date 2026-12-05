#include <QApplication>
#include <QLabel>
#include <QComboBox>
#include <QSlider>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QThread>
#include <QTimer>
#include <QDebug>
#include "CameraWorker.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // ---------- 界面 ----------
    auto *view = new QLabel("点【开始】");        // QLabel，不是 QLable
    view->setMinimumSize(880, 560);
    view->setAlignment(Qt::AlignCenter);
    view->setStyleSheet("background:#111;color:#888;");

    auto *modeBox = new QComboBox;
    modeBox->addItems({"原图", "灰度", "二值化", "Canny","形态学开运算","HSV"});   // 多个用 addItems

    auto *thresholdSlider = new QSlider(Qt::Horizontal);
    thresholdSlider->setRange(0, 255);
    thresholdSlider->setValue(100);

    auto *btnStart = new QPushButton("开始");
    auto *btnStop = new QPushButton("暂停");
    auto *status = new QLabel("未开始");

    // window 先建出来，布局直接以它为父对象
    QWidget window;
    window.resize(1280, 760);

    auto *right = new QVBoxLayout;
    right->addWidget(new QLabel("模式"));
    right->addWidget(modeBox);
    right->addWidget(new QLabel("阈值"));
    right->addWidget(thresholdSlider);
    right->addWidget(btnStart);
    right->addWidget(btnStop);
    right->addWidget(status);
    right->addStretch();

    auto *root = new QHBoxLayout(&window);       // 父对象就是 window
    root->addWidget(view, 1);
    root->addLayout(right);

    window.show();

    // ---------- 线程装配 ----------
    auto *thread = new QThread;
    auto *worker = new CameraWorker;
    worker->moveToThread(thread);

    QObject::connect(thread, &QThread::finished, worker, &QObject::deleteLater);

    QObject::connect(btnStart, &QPushButton::clicked, worker, &CameraWorker::start);
    QObject::connect(btnStop, &QPushButton::clicked, worker, &CameraWorker::stop);
    QObject::connect(modeBox, &QComboBox::currentIndexChanged,
                     worker, &CameraWorker::setMode);
    QObject::connect(thresholdSlider, &QSlider::valueChanged,
                     worker, &CameraWorker::setThreshold);

    QObject::connect(worker, &CameraWorker::frameReady, view, [view](const QImage &img) {
        view->setPixmap(QPixmap::fromImage(img).scaled(
            view->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
    });

    /*
     * // ① QImage → QPixmap：把"像素数据"转成"能上屏的图"
QPixmap pixmap = QPixmap::fromImage(img);

// ② 取目标尺寸：QLabel 当前的大小（窗口一拉就变）
QSize target = view->size();

// ③ 缩放：缩到目标尺寸，保持宽高比，用"快速"算法
pixmap = pixmap.scaled(target, Qt::KeepAspectRatio, Qt::FastTransformation);

// ④ 塞给 QLabel 显示，Qt 下次重绘时画出来
view->setPixmap(pixmap);
     */

    QObject::connect(worker, &CameraWorker::stats, status,
                     [status](double fps, int w, int h) {
                         status->setText(QString("FPS %1 | %2x%3")
                                             .arg(fps, 0, 'f', 1).arg(w).arg(h));
                     });
    QObject::connect(worker, &CameraWorker::log, status,
                     [status](const QString &text) { status->setText(text); });

    thread->start();

    const int ret = app.exec();

    thread->quit();
    thread->wait(3000);
    return ret;
}