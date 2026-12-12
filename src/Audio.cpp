// ====================================================================================
//  Audio.cpp  —  GAME SOUNDS (bonus)                                    (Yousef + team)
//  [AUDIO] Windows MCI player. Files in assets/audio (made by scripts/generate_audio.py).
//  Volumes are the 0-1000 numbers in init().
// ====================================================================================
#include "Audio.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>

#include <cstdlib>
#include <iostream>
#include <string>

#pragma comment(lib, "winmm.lib")

namespace {
    bool s_ready = false;
    float s_callSec = 4.0f;     // fallback if the length cannot be read
    float s_stepTimer = 0.0f;
    int s_nextStep = 0;
    float s_musicCheckTimer = 0.0f;
    bool s_musicReady = false;
    bool s_scene2PhoneRingPlaying = false;

    const int MUSIC_VOLUME = 90; // MCI uses a range of 0 to 1000.
    const float STEP_INTERVAL = 0.42f; // seconds between footsteps while walking
    const int STEP_SOUNDS = 3;

    // Sends one MCI command (e.g. "play music from 0"). Optional text result.
    bool send(const std::string& command, std::string* result = nullptr)
    {
        char buffer[256] = {};
        const MCIERROR error = mciSendStringA(command.c_str(), buffer, sizeof(buffer), nullptr);
        if (error != 0) {
            char message[256] = {};
            mciGetErrorStringA(error, message, sizeof(message));
            std::cerr << "Audio: '" << command << "' failed: " << message << '\n';
            return false;
        }
        if (result)
            *result = buffer;
        return true;
    }

    // Opens assets/audio/<file> under a short name (alias). mpegvideo supports volume + repeat.
    bool openSound(const std::string& file, const std::string& alias, int volume)
    {
        char fullPath[MAX_PATH] = {};
        GetFullPathNameA(("assets/audio/" + file).c_str(), MAX_PATH, fullPath, nullptr);
        if (!send("open \"" + std::string(fullPath) + "\" type mpegvideo alias " + alias))
            return false;
        if (!send("setaudio " + alias + " volume to " + std::to_string(volume))) {
            send("close " + alias);
            return false;
        }
        s_ready = true;
        return true;
    }

    void playFromStart(const std::string& alias)
    {
        if (s_ready)
            send("play " + alias + " from 0");
    }
}

namespace Audio {

// [AUDIO] Open every sound + start the background music (file name, alias, volume).
bool init()
{
    // Prefer a custom track and keep the bundled jazz as a fallback.
    for (const char* file : {"background.mp3", "background.wav", "music_jazz.wav"}) {
        const std::string path = std::string("assets/audio/") + file;
        if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES)
            continue;
        if (!openSound(file, "music", MUSIC_VOLUME))
            continue;
        // Start once so switching rooms keeps the current playback position.
        if (send("play music repeat")) {
            s_musicReady = true;
            std::cout << "Background music: " << file << '\n';
            break;
        }
        send("close music");
    }

    for (int i = 0; i < STEP_SOUNDS; ++i)
        openSound("footstep_" + std::to_string(i + 1) + ".wav", "step" + std::to_string(i), 550);
    for (int d = 0; d < 10; ++d)
        openSound("dtmf_" + std::to_string(d) + ".wav", "dtmf" + std::to_string(d), 700);
    openSound("call_911.wav", "call", 1000);
    openSound("scream.wav", "scream", 1000);
    openSound("interact_chime.wav", "chime", 600);
    openSound("swoosh.wav", "swoosh", 800);
    openSound("fan_switch.wav", "fan_switch", 550);
    openSound("computer_typing.wav", "computer_typing", 600);
    openSound("door_creak.wav", "door_creak", 600);
    openSound("scene2_phone_ring.wav", "scene2_phone_ring", 450);
    openSound("scene2_phone_scream.wav", "scene2_phone_scream", 1000);
    openSound("drawer_slide.wav", "drawer_slide", 500);
    openSound("paper_rustle.wav", "paper_rustle", 500);
    openSound("chair_roll.wav", "chair_roll", 500);

    // El scare byestanna tool el call sound bel zabt
    std::string length;
    if (send("set call time format milliseconds") && send("status call length", &length)) {
        const float ms = static_cast<float>(std::atof(length.c_str()));
        if (ms > 500.0f)
            s_callSec = ms / 1000.0f;
    }

    if (!s_ready)
        return false;
    std::cout << "Audio: ready (911 call " << s_callSec << " s)\n";
    return true;
}

void shutdown()
{
    if (s_ready)
        send("close all");
    s_ready = false;
    s_musicReady = false;
    s_scene2PhoneRingPlaying = false;
}

// [AUDIO] [MOVE] Keep the music looping + footsteps every STEP_INTERVAL while walking.
void update(float deltaTime, bool playerWalking)
{
    if (!s_ready)
        return;

    // Restart the loop if the audio device stops playback.
    s_musicCheckTimer += deltaTime;
    if (s_musicReady && s_musicCheckTimer > 1.0f) {
        s_musicCheckTimer = 0.0f;
        std::string mode;
        if (send("status music mode", &mode) && mode == "stopped")
            send("play music from 0 repeat");
    }

    // Footsteps: wa7da kol STEP_INTERVAL wa2t el mashy; awel 5atwa fawran
    if (!playerWalking) {
        s_stepTimer = 0.0f;
        return;
    }
    s_stepTimer -= deltaTime;
    if (s_stepTimer <= 0.0f) {
        playFromStart("step" + std::to_string(s_nextStep));
        s_nextStep = (s_nextStep + 1) % STEP_SOUNDS; // 3 variations so it is not repetitive
        s_stepTimer = STEP_INTERVAL;
    }
}

void updateScene2PhoneRing(bool closeToPhone)
{
    if (!s_ready || closeToPhone == s_scene2PhoneRingPlaying)
        return;

    s_scene2PhoneRingPlaying = closeToPhone;
    if (closeToPhone)
        send("play scene2_phone_ring from 0 repeat");
    else
        send("stop scene2_phone_ring");
}

void playDigit(int digit)
{
    if (digit >= 0 && digit <= 9)
        playFromStart("dtmf" + std::to_string(digit));
}

void play911Call() { playFromStart("call"); }
float callLengthSec() { return s_callSec; }
void playScream() { playFromStart("scream"); }
void playInteractChime() { playFromStart("chime"); }
void playSwoosh() { playFromStart("swoosh"); }
void playFanSwitch() { playFromStart("fan_switch"); }
void playComputerTyping() { playFromStart("computer_typing"); }
void playDoorCreak() { playFromStart("door_creak"); }
void playScene2PhoneScream() { playFromStart("scene2_phone_scream"); }
void playDrawerSlide() { playFromStart("drawer_slide"); }
void playPaperRustle() { playFromStart("paper_rustle"); }
void playChairRoll() { playFromStart("chair_roll"); }

} // namespace Audio
