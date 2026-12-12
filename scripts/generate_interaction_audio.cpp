// Build with Visual Studio Developer PowerShell: cl /std:c++17 /EHsc scripts\generate_interaction_audio.cpp mfplat.lib mfreadwrite.lib mfuuid.lib ole32.lib
// Run with no sound names to generate all assets from the included CC0 source clips and simple effects.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

using Microsoft::WRL::ComPtr;

namespace {
const int SAMPLE_RATE = 22050;
const double PI = 3.14159265358979323846;

std::vector<float> makeBuffer(double seconds)
{
    return std::vector<float>(static_cast<size_t>(seconds * SAMPLE_RATE), 0.0f);
}

void addSweep(std::vector<float>& sound, double start, double duration, double firstHz, double lastHz, float volume)
{
    const size_t first = static_cast<size_t>(start * SAMPLE_RATE);
    const size_t count = static_cast<size_t>(duration * SAMPLE_RATE);
    double phase = 0.0;
    for (size_t i = 0; i < count && first + i < sound.size(); ++i) {
        const double t = static_cast<double>(i) / SAMPLE_RATE;
        const double progress = t / duration;
        const double frequency = firstHz + (lastHz - firstHz) * progress;
        const double fadeIn = std::min(1.0, t / 0.01);
        const double fadeOut = std::min(1.0, (duration - t) / 0.04);
        sound[first + i] += static_cast<float>(std::sin(phase) * volume * fadeIn * fadeOut);
        phase += 2.0 * PI * frequency / SAMPLE_RATE;
    }
}

void addNoise(std::vector<float>& sound, double start, double duration, float volume, double cutoff, bool highPass, unsigned seed)
{
    const size_t first = static_cast<size_t>(start * SAMPLE_RATE);
    const size_t count = static_cast<size_t>(duration * SAMPLE_RATE);
    std::mt19937 generator(seed);
    std::uniform_real_distribution<float> random(-1.0f, 1.0f);
    const double alpha = 1.0 - std::exp(-2.0 * PI * cutoff / SAMPLE_RATE);
    double low = 0.0;
    for (size_t i = 0; i < count && first + i < sound.size(); ++i) {
        const double t = static_cast<double>(i) / SAMPLE_RATE;
        const double edge = std::min(1.0, std::min(t / 0.01, (duration - t) / 0.03));
        const double white = random(generator);
        low += alpha * (white - low);
        const double colored = highPass ? white - low : low;
        sound[first + i] += static_cast<float>(colored * volume * edge);
    }
}

void addClick(std::vector<float>& sound, double time, float volume)
{
    addNoise(sound, time, 0.035, volume, 6500.0, true, static_cast<unsigned>(time * 10000) + 17);
}

bool writeWav(const std::filesystem::path& path, const std::vector<float>& samples, bool normalize)
{
    std::filesystem::create_directories(path.parent_path());
    float peak = 0.0f;
    for (float sample : samples)
        peak = std::max(peak, std::abs(sample));
    const float scale = normalize && peak > 0.0001f ? 0.82f / peak : 1.0f;
    const uint32_t dataBytes = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    const uint32_t sampleRate = SAMPLE_RATE;
    const uint16_t channels = 1;
    const uint16_t bits = 16;
    const uint16_t blockAlign = channels * bits / 8;
    const uint32_t byteRate = sampleRate * blockAlign;

    std::ofstream file(path, std::ios::binary);
    if (!file)
        return false;
    const uint32_t riffSize = 36 + dataBytes;
    const uint32_t formatSize = 16;
    const uint16_t format = 1;
    file.write("RIFF", 4);
    file.write(reinterpret_cast<const char*>(&riffSize), 4);
    file.write("WAVEfmt ", 8);
    file.write(reinterpret_cast<const char*>(&formatSize), 4);
    file.write(reinterpret_cast<const char*>(&format), 2);
    file.write(reinterpret_cast<const char*>(&channels), 2);
    file.write(reinterpret_cast<const char*>(&sampleRate), 4);
    file.write(reinterpret_cast<const char*>(&byteRate), 4);
    file.write(reinterpret_cast<const char*>(&blockAlign), 2);
    file.write(reinterpret_cast<const char*>(&bits), 2);
    file.write("data", 4);
    file.write(reinterpret_cast<const char*>(&dataBytes), 4);
    for (float sample : samples) {
        const float value = std::max(-1.0f, std::min(1.0f, sample * scale));
        const int16_t pcm = static_cast<int16_t>(value * 32767.0f);
        file.write(reinterpret_cast<const char*>(&pcm), sizeof(pcm));
    }
    return file.good();
}

bool wantsSound(const std::vector<std::string>& selected, const std::string& name)
{
    return std::find(selected.begin(), selected.end(), "all") != selected.end()
        || std::find(selected.begin(), selected.end(), name) != selected.end();
}

bool makeEffects(const std::filesystem::path& outDir, const std::vector<std::string>& selected)
{
    std::vector<float> sound;
    if (wantsSound(selected, "fan")) {
        sound = makeBuffer(1.25);
        addClick(sound, 0.0, 0.45f);
        addSweep(sound, 0.08, 1.05, 48.0, 92.0, 0.22f);
        addSweep(sound, 0.10, 1.00, 96.0, 184.0, 0.07f);
        addNoise(sound, 0.08, 1.05, 0.16f, 420.0, false, 31);
        if (!writeWav(outDir / "fan_switch.wav", sound, true)) return false;
    }

    if (wantsSound(selected, "ring")) {
        sound = makeBuffer(2.2);
        for (double start : {0.05, 0.82}) {
            for (double frequency : {440.0, 480.0, 880.0, 960.0})
                addSweep(sound, start, 0.58, frequency, frequency, static_cast<float>(frequency > 500.0 ? 0.10 : 0.24));
        }
        if (!writeWav(outDir / "scene2_phone_ring.wav", sound, true)) return false;
    }

    return true;
}

bool convertAudioToWav(const std::filesystem::path& input, const std::filesystem::path& output, double maxSeconds, bool requireFullDuration)
{
    if (maxSeconds <= 0.0)
        return false;
    const size_t maxSamples = static_cast<size_t>(maxSeconds * SAMPLE_RATE);
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool uninitializeCom = SUCCEEDED(comResult);
    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE)
        return false;
    HRESULT hr = MFStartup(MF_VERSION);
    if (FAILED(hr)) {
        if (uninitializeCom) CoUninitialize();
        return false;
    }

    ComPtr<IMFSourceReader> reader;
    ComPtr<IMFMediaType> type;
    auto cleanup = [&]() {
        type.Reset();
        reader.Reset();
        MFShutdown();
        if (uninitializeCom) CoUninitialize();
    };

    const std::wstring inputPath = input.wstring();
    hr = MFCreateSourceReaderFromURL(inputPath.c_str(), nullptr, &reader);
    if (FAILED(hr)) {
        cleanup();
        return false;
    }

    reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    hr = reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), TRUE);
    if (FAILED(hr)) {
        cleanup();
        return false;
    }

    hr = MFCreateMediaType(&type);
    if (SUCCEEDED(hr)) hr = type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    if (SUCCEEDED(hr)) hr = type->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, SAMPLE_RATE);
    if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 1);
    if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 2);
    if (SUCCEEDED(hr)) hr = type->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, SAMPLE_RATE * 2);
    if (SUCCEEDED(hr)) hr = reader->SetCurrentMediaType(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), nullptr, type.Get());
    if (FAILED(hr)) {
        cleanup();
        return false;
    }

    std::vector<float> samples;
    samples.reserve(maxSamples);
    while (samples.size() < maxSamples) {
        DWORD flags = 0;
        ComPtr<IMFSample> sample;
        hr = reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_AUDIO_STREAM), 0, nullptr, &flags, nullptr, &sample);
        if (FAILED(hr) || (flags & MF_SOURCE_READERF_ENDOFSTREAM))
            break;
        if (!sample)
            continue;

        ComPtr<IMFMediaBuffer> buffer;
        hr = sample->ConvertToContiguousBuffer(&buffer);
        if (FAILED(hr))
            break;
        BYTE* data = nullptr;
        DWORD length = 0;
        hr = buffer->Lock(&data, nullptr, &length);
        if (FAILED(hr))
            break;
        const int16_t* pcm = reinterpret_cast<const int16_t*>(data);
        const size_t count = std::min(static_cast<size_t>(length / 2),
                                      maxSamples - samples.size());
        for (size_t i = 0; i < count; ++i)
            samples.push_back(pcm[i] / 32768.0f);
        buffer->Unlock();
    }

    const bool complete = samples.size() == maxSamples;
    const bool written = !samples.empty() && (!requireFullDuration || complete) && writeWav(output, samples, true);
    cleanup();
    return written;
}

bool extractFirstFiveSeconds(const std::filesystem::path& input, const std::filesystem::path& output)
{
    return convertAudioToWav(input, output, 5.0, true);
}

bool makeRecordedEffects(const std::filesystem::path& outDir, const std::vector<std::string>& selected)
{
    struct SourceEffect {
        const char* name;
        const char* sourceFile;
        const char* outputFile;
    };
    const SourceEffect effects[] = {
        {"computer", "computer_typing_fossarts_cc0.mp3", "computer_typing.wav"},
        {"door", "door_open_close_stib_cc0.mp3", "door_creak.wav"},
        {"chair", "chair_roll_in_panska_benda_cc0.mp3", "chair_roll.wav"},
        {"paper", "paper_pickup_scholzi982_cc0.mp3", "paper_rustle.wav"},
        {"drawer", "drawer_open_fossarts_cc0.mp3", "drawer_slide.wav"}
    };

    for (const SourceEffect& effect : effects) {
        if (!wantsSound(selected, effect.name))
            continue;
        const std::filesystem::path source = std::filesystem::absolute(outDir / "source" / effect.sourceFile);
        const std::filesystem::path output = std::filesystem::absolute(outDir / effect.outputFile);
        if (!convertAudioToWav(source, output, 15.0, false)) {
            std::cerr << "Could not convert source recording: " << source.string() << '\n';
            return false;
        }
    }
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc < 3) {
        std::cerr << "Usage: generate_interaction_audio.exe <output-folder> <scream.mp4> [fan computer door ring drawer paper chair scream]\n";
        return 1;
    }

    const std::filesystem::path outDir = argv[1];
    const std::filesystem::path screamVideo = argv[2];
    std::vector<std::string> selected;
    const std::vector<std::string> valid = {"all", "fan", "computer", "door", "ring", "drawer", "paper", "chair", "scream"};
    if (argc == 3) {
        selected.push_back("all");
    } else {
        for (int i = 3; i < argc; ++i) {
            const std::string name = argv[i];
            if (std::find(valid.begin(), valid.end(), name) == valid.end()) {
                std::cerr << "Unknown sound name: " << name << '\n';
                return 1;
            }
            selected.push_back(name);
        }
    }

    if (!makeEffects(outDir, selected)) {
        std::cerr << "Could not write the requested interaction sound files.\n";
        return 1;
    }
    if (!makeRecordedEffects(outDir, selected))
        return 1;
    if (wantsSound(selected, "scream")
        && !extractFirstFiveSeconds(screamVideo, outDir / "scene2_phone_scream.wav")) {
        std::cerr << "Could not extract five seconds of audio from the supplied video.\n";
        return 1;
    }
    std::cout << "Created the requested interaction sound files.\n";
    return 0;
}
