#include "audio_player.h"
#include "audio_codec.h"
#include "board.h"
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>
#include "wav_parser.h"

#define TAG "AudioPlayer"

AudioPlayer& AudioPlayer::GetInstance() {
    static AudioPlayer instance;
    return instance;
}

AudioPlayer::AudioPlayer() : is_playing_(false), play_task_handle_(NULL) {
    mutex_ = xSemaphoreCreateMutex();
}

bool AudioPlayer::Play(const char* filePath) {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (is_playing_) {
        xSemaphoreGive(mutex_);
        ESP_LOGW(TAG, "Already playing an audio file.");
        return false;
    }

    FILE* fp = fopen(filePath, "r");
    if (!fp) {
        xSemaphoreGive(mutex_);
        ESP_LOGE(TAG, "Failed to open file: %s", filePath);
        return false;
    }

    is_playing_ = true;
    xSemaphoreGive(mutex_);

    xTaskCreate(PlayTask, "PlayTask", 4096, (void*)fp, 5, &play_task_handle_);
    return true;
}

bool AudioPlayer::IsPlaying() {
    bool is_playing;
    xSemaphoreTake(mutex_, portMAX_DELAY);
    is_playing = is_playing_;
    xSemaphoreGive(mutex_);
    return is_playing;
}

void AudioPlayer::Stop() {
    xSemaphoreTake(mutex_, portMAX_DELAY);
    if (is_playing_ && play_task_handle_) {
        vTaskDelete(play_task_handle_);
        play_task_handle_ = NULL;
        is_playing_ = false;
    }
    xSemaphoreGive(mutex_);
}

void AudioPlayer::PlayTask(void* arg) {
    FILE* fp = (FILE*)arg;
    auto audio_codec = Board::GetInstance().GetAudioCodec();

    WavParser parser(fp);
    if (!parser.Parse()) {
        ESP_LOGE(TAG, "Failed to parse WAV file.");
        fclose(fp);
        AudioPlayer::GetInstance().is_playing_ = false;
        vTaskDelete(NULL);
        return;
    }

    audio_codec->SetVolume(100);
    audio_codec->SetOutputSampleRate(parser.GetSampleRate());

    size_t buffer_size = 2048;
    uint8_t* buffer = (uint8_t*)malloc(buffer_size);
    size_t bytes_read;

    while ((bytes_read = parser.ReadAudioData(buffer, buffer_size)) > 0) {
        audio_codec->Write(buffer, bytes_read);
    }

    free(buffer);
    fclose(fp);

    auto& player = AudioPlayer::GetInstance();
    xSemaphoreTake(player.mutex_, portMAX_DELAY);
    player.is_playing_ = false;
    player.play_task_handle_ = NULL;
    xSemaphoreGive(player.mutex_);

    vTaskDelete(NULL);
}
