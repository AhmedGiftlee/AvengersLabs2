#include "Audio.h"  // Use the shared sound playback functions.

#define WIN32_LEAN_AND_MEAN  // Limit the Windows header to the APIs this program needs.
#define NOMINMAX  // Keep Windows macros from replacing C++ min and max.
#include <windows.h>  // Use Windows paths and file checks.
#include <mmsystem.h>  // Use the Windows multimedia commands for audio.

#include <cstdlib>  // Convert the sound duration reply into a number.
#include <iostream>  // Report loading and rendering errors in the console.
#include <string>  // Store object names and asset paths as text.

#pragma comment(lib, "winmm.lib")  // Link the Windows multimedia library for these commands.

namespace {  // Keep these helpers private to this source file.
    bool s_ready = false;  // Track whether any audio opened successfully.
    float s_callSec = 4.0f;     // fallback if the length cannot be read | Use four seconds until the phone recording reports its length.
    float s_stepTimer = 0.0f;  // Count down to the next footstep.
    int s_nextStep = 0;  // Cycle through the different step recordings.
    float s_musicCheckTimer = 0.0f;  // Track when to check whether the background track needs restarting.
    bool s_musicReady = false;  // Avoid playback checks until a track opens successfully.
    bool s_scene2PhoneRingPlaying = false;  // Remember the ringing state so playback does not restart every frame.

    const int MUSIC_VOLUME = 90; // MCI uses a range of 0 to 1000. | MCI volume uses a thousand-point scale, so the music plays quietly.
    const float STEP_INTERVAL = 0.42f; // seconds between footsteps while walking | Set the time between steps in seconds.
    const int STEP_SOUNDS = 3;  // The step index wraps after three recordings.

    // Sends one MCI command (e.g. "play music from 0"). Optional text result.
    bool send(const std::string& command, std::string* result = nullptr)  // Send a Windows media command and optionally capture its reply.
    {
        char buffer[256] = {};  // Reserve room for the reply text.
        const MCIERROR error = mciSendStringA(command.c_str(), buffer, sizeof(buffer), nullptr);  // Ask the Windows multimedia interface to perform the command.
        if (error != 0) {  // A nonzero result identifies a playback error.
            char message[256] = {};  // Reserve space for a readable error message.
            mciGetErrorStringA(error, message, sizeof(message));  // Convert the numeric error into text.
            std::cerr << "Audio: '" << command << "' failed: " << message << '\n';  // Print the failed command and reason.
            return false;  // Report the problem to the caller.
        }
        if (result)  // Only write a reply when the caller provided storage.
            *result = buffer;  // Copy the text before the local buffer disappears.
        return true;  // Report that the command succeeded.
    }

    // Opens assets/audio/<file> under a short name (alias). mpegvideo supports volume + repeat.
    bool openSound(const std::string& file, const std::string& alias, int volume)  // Open a file under a short playback name and set its individual volume.
    {
        char fullPath[MAX_PATH] = {};  // Reserve a Windows path buffer.
        GetFullPathNameA(("assets/audio/" + file).c_str(), MAX_PATH, fullPath, nullptr);  // Resolve the file relative to the project's audio folder.
        if (!send("open \"" + std::string(fullPath) + "\" type mpegvideo alias " + alias))  // Register the file with its alias so later calls can replay it.
            return false;  // Skip files the media system could not open.
        if (!send("setaudio " + alias + " volume to " + std::to_string(volume))) {  // Use the requested volume for this recording.
            send("close " + alias);  // Release the alias if setting its volume failed.
            return false;  // Allow another candidate to be tried.
        }
        s_ready = true;  // At least one recording is now available.
        return true;  // Confirm this particular file opened successfully.
    }

    void playFromStart(const std::string& alias)  // Replay a short interaction sound from its beginning.
    {
        if (s_ready)  // Only issue playback commands after initialisation.
            send("play " + alias + " from 0");  // Rewind the specified cue on each new event.
    }
}

namespace Audio {  // Group the following operations under the Audio name.

// [AUDIO] Open every sound + start the background music (file name, alias, volume).
bool init()  // Prepare reusable audio names and choose one background track.
{
    // Prefer a custom track and keep the bundled jazz as a fallback.
    for (const char* file : {"background.mp3", "background.wav", "music_jazz.wav"}) {  // Try the preferred background file before fallback tracks.
        const std::string path = std::string("assets/audio/") + file;  // Construct the candidate's local path.
        if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES)  // Test whether the candidate exists.
            continue;  // Move on to the next possible soundtrack.
        if (!openSound(file, "music", MUSIC_VOLUME))  // Apply the music volume when registering the track.
            continue;  // Try the next file when this one cannot be opened.
        // Start once so switching rooms keeps the current playback position.
        if (send("play music repeat")) {  // Ask the audio device to loop the music.
            s_musicReady = true;  // Allow subsequent playback status checks.
            std::cout << "Background music: " << file << '\n';  // Identify the active soundtrack in the console.
            break;  // Stop searching once a loop starts.
        }
        send("close music");  // Free the alias before trying the next candidate.
    }

    for (int i = 0; i < STEP_SOUNDS; ++i)  // Give each step recording its own playback name.
        openSound("footstep_" + std::to_string(i + 1) + ".wav", "step" + std::to_string(i), 550);  // Translate the zero-based step index to a one-based filename.
    for (int digit = 0; digit < 10; ++digit)  // Register a phone tone for every decimal digit.
        openSound("dtmf_" + std::to_string(digit) + ".wav", "dtmf" + std::to_string(digit), 700);  // Build matching file and playback names for that digit.
    openSound("call_911.wav", "call", 1000);  // Register call_911.wav for replay at the selected volume.
    openSound("scream.wav", "scream", 1000);  // Register scream.wav for replay at the selected volume.
    openSound("interact_chime.wav", "chime", 600);  // Register interact_chime.wav for replay at the selected volume.
    openSound("swoosh.wav", "swoosh", 800);  // Register swoosh.wav for replay at the selected volume.
    openSound("fan_switch.wav", "fan_switch", 550);  // Register fan_switch.wav for replay at the selected volume.
    openSound("computer_typing.wav", "computer_typing", 600);  // Register the typing sound for the reception computer.
    openSound("door_creak.wav", "door_creak", 600);  // Register door_creak.wav for replay at the selected volume.
    openSound("scene2_phone_ring.wav", "scene2_phone_ring", 450);  // Register scene2_phone_ring.wav for replay at the selected volume.
    openSound("scene2_phone_scream.wav", "scene2_phone_scream", 1000);  // Register scene2_phone_scream.wav for replay at the selected volume.
    openSound("drawer_slide.wav", "drawer_slide", 500);  // Register drawer_slide.wav for replay at the selected volume.
    openSound("paper_rustle.wav", "paper_rustle", 500);  // Register paper_rustle.wav for replay at the selected volume.
    openSound("chair_roll.wav", "chair_roll", 500);  // Register chair_roll.wav for replay at the selected volume.

    // El scare byestanna tool el call sound bel zabt
    std::string length;  // Hold the media driver's duration reply.
    if (send("set call time format milliseconds") && send("status call length", &length)) {  // Ask for the recording length in milliseconds.
        const float lengthMs = static_cast<float>(std::atof(length.c_str()));  // Convert the numeric reply from text to a floating-point value.
        if (lengthMs > 500.0f)  // Keep the fallback if the duration looks implausibly short.
            s_callSec = lengthMs / 1000.0f;  // Convert milliseconds to seconds for Interaction's timer.
    }

    if (!s_ready)  // Check whether any recording opened.
        return false;  // Report an unavailable audio system.
    std::cout << "Audio: ready (911 call " << s_callSec << " s)\n";  // Print the call duration used for scripted timing.
    return true;  // Tell main that sound playback is available.
}

void shutdown()  // Release the media handles when the game exits.
{
    if (s_ready)  // Close active media only after initialisation.
        send("close all");  // Release the playback aliases.
    s_ready = false;  // Prevent subsequent playback requests.
    s_musicReady = false;  // Stop monitoring the soundtrack.
    s_scene2PhoneRingPlaying = false;  // Clear the remembered phone state.
}

// [AUDIO] [MOVE] Keep the music looping + footsteps every STEP_INTERVAL while walking.
void update(float deltaTime, bool playerWalking)  // Called once per picture to maintain music and time footsteps.
{
    if (!s_ready)  // Skip all updates if no sound is available.
        return;  // Leave playback untouched if startup did not open any sound.

    // Restart the loop if the audio device stops playback.
    s_musicCheckTimer += deltaTime;  // Accumulate seconds rather than counting frames.
    if (s_musicReady && s_musicCheckTimer > 1.0f) {  // Limit playback status checks to about once a second.
        s_musicCheckTimer = 0.0f;  // Begin the next check interval.
        std::string mode;  // Reserve a string for the Windows playback status.
        if (send("status music mode", &mode) && mode == "stopped")  // Detect a stopped background track.
            send("play music from 0 repeat");  // Restart it from the beginning if looping stopped.
    }

    // Footsteps: wa7da kol STEP_INTERVAL wa2t el mashy; awel 5atwa fawran
    if (!playerWalking) {  // Suppress step sounds while stationary or using a close-up.
        s_stepTimer = 0.0f;  // Allow an immediate step when walking resumes.
        return;  // Stop here so standing still cannot trigger footsteps.
    }
    s_stepTimer -= deltaTime;  // Subtract elapsed seconds rather than counting frames.
    if (s_stepTimer <= 0.0f) {  // Play another step once the interval expires.
        playFromStart("step" + std::to_string(s_nextStep));  // Use the current recording in the rotation.
        s_nextStep = (s_nextStep + 1) % STEP_SOUNDS; // 3 variations so it is not repetitive | Wrap the recording number back to zero after the last sound.
        s_stepTimer = STEP_INTERVAL;  // Restart the step countdown.
    }
}

void updateScene2PhoneRing(bool closeToPhone)  // React only when proximity ringing needs to start or stop.
{
    if (!s_ready || closeToPhone == s_scene2PhoneRingPlaying)  // Skip duplicate requests to avoid restarting the recording.
        return;  // Keep the existing phone loop state until eligibility changes.

    s_scene2PhoneRingPlaying = closeToPhone;  // Remember the new state for the next call.
    if (closeToPhone)  // When eligible and near the phone, start the ring.
        send("play scene2_phone_ring from 0 repeat");  // Loop until the player picks up or moves away.
    else  // The player has left the eligible ringing state.
        send("stop scene2_phone_ring");  // Stop the loop without playing another cue.
}

void playDigit(int digit)  // Select a tone for the reception phone keypad.
{
    if (digit >= 0 && digit <= 9)  // Reject inputs outside the ten digit recordings.
        playFromStart("dtmf" + std::to_string(digit));  // Play the tone matching the typed digit.
}

void play911Call() { playFromStart("call"); }  // Start the waiting-room scripted phone call.
float callLengthSec() { return s_callSec; }  // Supply the duration used by the scare sequence.
void playScream() { playFromStart("scream"); }  // Play the waiting-room scream cue.
void playInteractChime() { playFromStart("chime"); }  // Replay the interaction chime.
void playSwoosh() { playFromStart("swoosh"); }  // Mark a room switch with a transition sound.
void playFanSwitch() { playFromStart("fan_switch"); }  // Give the wall switch its own click.
void playComputerTyping() { playFromStart("computer_typing"); }  // Replay the computer interaction from its first sample.
void playDoorCreak() { playFromStart("door_creak"); }  // Play the waiting-room door sound.
void playScene2PhoneScream() { playFromStart("scene2_phone_scream"); }  // Use the pickup sound separately from proximity ringing.
void playDrawerSlide() { playFromStart("drawer_slide"); }  // Match the Dr Room drawer interaction.
void playPaperRustle() { playFromStart("paper_rustle"); }  // Play the sound for lifting the cart note.
void playChairRoll() { playFromStart("chair_roll"); }  // Match the chair rotation with rolling audio.

} // namespace Audio
