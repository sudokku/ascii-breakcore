#include "TempoDetector.hpp"
#include <aubio/aubio.h>
#include <sndfile.h>
#include <iostream>
#include <vector>
#include <cmath>

float TempoDetector::detectTempo(const std::string& filepath) {
    // Load audio file
    SF_INFO sfinfo;
    SNDFILE* file = sf_open(filepath.c_str(), SFM_READ, &sfinfo);
    
    if (!file) {
        std::cerr << "[TempoDetector] Failed to open file: " << filepath << std::endl;
        return 0.0f;
    }
    
    uint_t samplerate = sfinfo.samplerate;
    uint_t channels = sfinfo.channels;
    uint_t hop_size = 512;
    uint_t win_size = 1024;
    
    // Create tempo detection object
    aubio_tempo_t* tempo = new_aubio_tempo("default", win_size, hop_size, samplerate);
    
    if (!tempo) {
        std::cerr << "[TempoDetector] Failed to create tempo detector" << std::endl;
        sf_close(file);
        return 0.0f;
    }
    
    // Create input and output vectors
    fvec_t* input = new_fvec(hop_size);
    fvec_t* output = new_fvec(1);
    
    // Read samples and detect tempo
    std::vector<float> samples(hop_size * channels);
    float detected_bpm = 0.0f;
    int beat_count = 0;
    
    while (sf_readf_float(file, samples.data(), hop_size) == hop_size) {
        // Convert to mono if needed
        for (uint_t i = 0; i < hop_size; i++) {
            if (channels == 1) {
                input->data[i] = samples[i];
            } else {
                // Average channels
                float sum = 0.0f;
                for (uint_t c = 0; c < channels; c++) {
                    sum += samples[i * channels + c];
                }
                input->data[i] = sum / channels;
            }
        }
        
        // Process audio
        aubio_tempo_do(tempo, input, output);
        
        // Check if beat detected
        if (output->data[0] != 0) {
            beat_count++;
        }
    }
    
    // Get detected BPM
    detected_bpm = aubio_tempo_get_bpm(tempo);
    
    // Clean up
    del_fvec(input);
    del_fvec(output);
    del_aubio_tempo(tempo);
    sf_close(file);
    
    // Validate BPM (typical range for breakcore/electronic music)
    if (detected_bpm < 60.0f || detected_bpm > 400.0f) {
        std::cerr << "[TempoDetector] Detected BPM out of range: " << detected_bpm << std::endl;
        return 0.0f;
    }
    
    return detected_bpm;
}

