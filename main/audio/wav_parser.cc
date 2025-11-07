#include "wav_parser.h"
#include <esp_log.h>
#include <string.h>

#define TAG "WavParser"

WavParser::WavParser(FILE* fp) : fp_(fp) {}

bool WavParser::Parse() {
    char header[44];
    if (fread(header, 1, 44, fp_) != 44) {
        ESP_LOGE(TAG, "Failed to read WAV header.");
        return false;
    }

    if (strncmp(header, "RIFF", 4) != 0 || strncmp(header + 8, "WAVE", 4) != 0) {
        ESP_LOGE(TAG, "Invalid WAV file format.");
        return false;
    }

    num_channels_ = *(uint16_t*)(header + 22);
    sample_rate_ = *(uint32_t*)(header + 24);
    bits_per_sample_ = *(uint16_t*)(header + 34);

    // Find "data" chunk
    char chunk_id[4];
    uint32_t chunk_size;
    while (true) {
        if (fread(chunk_id, 1, 4, fp_) != 4) {
            ESP_LOGE(TAG, "Failed to find data chunk.");
            return false;
        }
        if (fread(&chunk_size, 1, 4, fp_) != 4) {
            ESP_LOGE(TAG, "Failed to read chunk size.");
            return false;
        }
        if (strncmp(chunk_id, "data", 4) == 0) {
            data_start_pos_ = ftell(fp_);
            break;
        }
        fseek(fp_, chunk_size, SEEK_CUR);
    }

    ESP_LOGI(TAG, "WAV file parsed successfully: %d channels, %d Hz, %d bits", num_channels_, sample_rate_, bits_per_sample_);
    return true;
}

uint32_t WavParser::GetSampleRate() {
    return sample_rate_;
}

uint16_t WavParser::GetNumChannels() {
    return num_channels_;
}

uint16_t WavParser::GetBitsPerSample() {
    return bits_per_sample_;
}

size_t WavParser::ReadAudioData(uint8_t* buffer, size_t size) {
    return fread(buffer, 1, size, fp_);
}
