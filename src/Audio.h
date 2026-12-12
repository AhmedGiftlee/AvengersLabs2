// [AUDIO] Game sounds — see Audio.cpp.
#ifndef AVENGERS_AUDIO_H
#define AVENGERS_AUDIO_H

// Uses the Windows MCI player so audio adds no third-party library.
namespace Audio {
    // Opens the audio files and starts the background music.
    bool init();
    void shutdown();

    // Call once per frame to update music and footsteps.
    void update(float deltaTime, bool playerWalking);
    // Starts or stops the Scene 2 phone ring based on player distance.
    void updateScene2PhoneRing(bool closeToPhone);

    void playDigit(int digit);
    void play911Call();
    float callLengthSec();
    void playScream();
    void playInteractChime();
    void playSwoosh();
    void playFanSwitch();
    void playComputerTyping();
    void playDoorCreak();
    void playScene2PhoneScream();
    void playDrawerSlide();
    void playPaperRustle();
    void playChairRoll();
}

#endif
