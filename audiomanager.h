#pragma once
#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include <QObject>

class QMediaPlayer;
class QAudioOutput;
class QSoundEffect;
class QTimer;

class AudioManager : public QObject
{
    Q_OBJECT
public:
    static AudioManager& instance();

    void init();                       // 初始化播放器与音效对象
    void shutdown();                   // 退出前释放音频对象
    void playBgm(const QString& res);  // 例如 ":/audio/bgm.mp3"
    void stopBgm();

    void setVolume(int v);             // 0~100
    int  volume() const;

    void setMuted(bool m);
    bool isMuted() const;

    void setSfxMuted(bool m);
    bool isSfxMuted() const;

    void playClickSfx();
    void playClearSfx();

private:
    explicit AudioManager(QObject* parent = nullptr);
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    void saveSettings();      // 防抖延迟保存
    void saveSettingsNow();   // 立即写入配置文件

private:
    QTimer* m_saveTimer = nullptr;
    QMediaPlayer* m_player;
    QAudioOutput* m_output;

    // 复用音效对象
    QSoundEffect* m_clickSfx;
    QSoundEffect* m_clearSfx;

    int m_volume;
    bool m_muted;
    bool m_sfxMuted;
};

#endif