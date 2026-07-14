#ifndef VLCTS_H
#define VLCTS_H

#include <QMainWindow>
#include <QProcess>
#include <vlc/vlc.h>
namespace Ui {
class vlcts;
}

class vlcts : public QMainWindow
{
    Q_OBJECT

public:
    explicit vlcts(QWidget *parent = nullptr);
    ~vlcts();
    
private slots:
    void on_pushButton_clicked();

    void on_pushButton_2_clicked();

private:
    void playStream(const char *url);
    void cleanupPlayer();
    void updateButtonText();

    Ui::vlcts *ui;
    libvlc_instance_t *instance = nullptr;
    libvlc_media_t *media = nullptr;
    libvlc_media_player_t *player = nullptr;
    int streamfg = 0;
    static const char *const mainstream;
    static const char *const sonstream;

    QProcess *audioProcess = nullptr;
    bool callActive = false;
};

#endif // VLCTS_H