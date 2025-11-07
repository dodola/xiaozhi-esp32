#ifndef _AUDIO_PLAYER_H_
#define _AUDIO_PLAYER_H_

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>

class AudioPlayer {
public:
    static AudioPlayer& GetInstance();
    bool Play(const char* filePath);
    bool IsPlaying();
    void Stop();

private:
    AudioPlayer();
    static void PlayTask(void* arg);

    bool is_playing_;
    TaskHandle_t play_task_handle_;
    SemaphoreHandle_t mutex_;
};

#endif // _AUDIO_PLAYER_H_
