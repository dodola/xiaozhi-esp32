#ifndef _WAV_PARSER_H_
#define _WAV_PARSER_H_

#include <stdio.h>
#include <stdint.h>

class WavParser {
public:
    WavParser(FILE* fp);
    bool Parse();
    uint32_t GetSampleRate();
    uint16_t GetNumChannels();
    uint16_t GetBitsPerSample();
    size_t ReadAudioData(uint8_t* buffer, size_t size);

private:
    FILE* fp_;
    uint32_t sample_rate_;
    uint16_t num_channels_;
    uint16_t bits_per_sample_;
    size_t data_start_pos_;
};

#endif // _WAV_PARSER_H_
