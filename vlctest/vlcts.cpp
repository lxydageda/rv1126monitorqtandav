#include "vlcts.h"
#include "ui_vlcts.h"
const char *const vlcts::mainstream = "rtsp://192.168.100.75/live/main_stream";
const char *const vlcts::sonstream = "rtsp://192.168.100.75:553/live/son_stream";
vlcts::vlcts(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::vlcts)
{
    ui->setupUi(this);
    instance =libvlc_new(0,NULL);
    playStream(mainstream);
    updateButtonText();
    ui->pushButton_2->setText(QString::fromUtf8("开启通话"));
}

vlcts::~vlcts()
{
    if (audioProcess) {
        audioProcess->terminate();
        if (!audioProcess->waitForFinished(3000))
            audioProcess->kill();
        delete audioProcess;
    }
    cleanupPlayer();
    if (instance)
        libvlc_release(instance);
    delete ui;
}

void vlcts::on_pushButton_clicked()
{
    streamfg = (streamfg + 1) % 2;
    playStream(streamfg == 1 ? sonstream : mainstream);
    updateButtonText();
}
void vlcts::playStream(const char *url)
{
    cleanupPlayer();
    media = libvlc_media_new_location(instance, url);
    player = libvlc_media_player_new_from_media(media);
    libvlc_media_player_set_xwindow(player, ui->label->winId());
    libvlc_media_player_play(player);
}
void vlcts::cleanupPlayer()
{
    if (player) {
        libvlc_media_player_stop(player);
        libvlc_media_player_release(player);
        player = nullptr;
    }
    if (media) {
        libvlc_media_release(media);
        media = nullptr;
    }
}
void vlcts::updateButtonText()
{
    ui->pushButton->setText(streamfg == 0
        ? QString::fromUtf8("当前: 主流  点击切换子流")
        : QString::fromUtf8("当前: 子流  点击切换主流"));
}
void vlcts::on_pushButton_2_clicked()
{
    if (!callActive) {
        audioProcess = new QProcess(this);
        audioProcess->start("/home/zj/share/av_qtconnect/a.out");
        if (audioProcess->waitForStarted(3000)) {
            callActive = true;
            ui->pushButton_2->setText(QString::fromUtf8("关闭通话"));
        } else {
            delete audioProcess;
            audioProcess = nullptr;
        }
    } else {
        audioProcess->terminate();
        if (!audioProcess->waitForFinished(3000))
            audioProcess->kill();
        delete audioProcess;
        audioProcess = nullptr;
        callActive = false;
        ui->pushButton_2->setText(QString::fromUtf8("开启通话"));
    }
}