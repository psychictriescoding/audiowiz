# Audio Wiz

**Audio Wiz**  
*(made by p$ychic)*

Audio Wiz is a transparent FL Studio Master insert with a separate Windows companion application. The VST3 leaves FL Studio's normal monitoring path alone and sends a second copy over local shared memory to **Audio Wiz Bridge**.

## What works in this development build

- VST3 Master insert with independent send enable and send trim.
- Audio Wiz Bridge companion app with a Windows output-device selector.
- Local shared-memory stereo PCM transport; no network traffic.
- OBS can capture the Bridge process using Application Audio Capture on supported Windows 10/11 versions. This OBS route does not require VB-CABLE.
- The Bridge requests the plug-in host's sample rate for its selected output device. If the device cannot open at that rate, the Bridge reports a warning.

## Important Discord limitation

This build does not yet create a Windows microphone/recording endpoint. Discord cannot select an ordinary desktop application's playback stream as a microphone just because the app is running. To remove VB-CABLE for Discord, Audio Wiz still needs its own properly packaged Windows virtual audio driver. The driver work is documented in Driver/README.md.

Until that driver is complete, Discord still needs VB-CABLE or another virtual microphone device. Do not assume the OBS no-cable route also makes Discord work without a cable.

## Signal path

~~~text
FL Studio Master
   ├── normal output → interface → headphones / speakers
   └── Audio Wiz VST3 → local shared-memory ring → Audio Wiz Bridge
                                                    └── selected Windows output
~~~

The Bridge's selected playback output is useful for OBS Application Audio Capture. Avoid capturing both FL Studio and Audio Wiz Bridge in OBS at the same time, or you may hear/record a doubled signal. Do not route the Bridge output back into the FL Studio Master.

## First-time test: OBS without VB-CABLE

1. Download the Audio-Wiz-Windows artifact from the latest successful GitHub Actions run on the feature/audio-wiz-vst3 branch.
2. Extract the VST3 and Bridge application.
3. Install the VST3 by copying Audio Wiz.vst3 into a VST3 folder FL Studio scans, then rescan plug-ins.
4. Start Audio Wiz Bridge.exe and choose the output device for the broadcast copy.
5. In FL Studio, put Audio Wiz at the end of the Master effects chain.
6. Open the plug-in and enable SEND AUDIO. The status should change to BRIDGE CONNECTED.
7. In OBS, add Application Audio Capture and choose Audio Wiz Bridge. Disable any other OBS source that also captures the same FL Studio master audio.
8. Play audio in FL Studio and check OBS's meter. Confirm your headphones still receive FL Studio normally.

For cleanest results, set the Windows output device format and FL Studio audio device to the same sample rate (normally 48 kHz). The first prototype has no adaptive clock-drift correction or sample-rate conversion yet. Keep the rates matched and test before relying on it.

## Build from source

Requires CMake 3.22+, Visual Studio with C++ desktop tools, Windows SDK, and internet access for CMake to fetch JUCE 8.0.6.

~~~powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target AudioWiz_VST3 AudioWizBridge
~~~

Outputs:
- build/AudioWiz_artefacts/Release/VST3/Audio Wiz.vst3
- build/AudioWizBridge_artefacts/Release/Audio Wiz Bridge.exe

## Known prototype limitations

- The Bridge output is a playback endpoint, not a virtual microphone. Discord's cable-free route is not implemented yet.
- The local ring buffer drops new frames if full rather than blocking FL Studio's audio thread.
- No adaptive clock-drift correction, sample-rate conversion, installer, code signing, crash recovery, or production driver package yet.
- Test with a non-critical session first. Do not rely on this build for a live broadcast until verified on your own audio interface and DAW settings.

## Licensing

This project currently uses JUCE 8. JUCE is dual-licensed under AGPLv3 or a commercial license. Review JUCE's licensing terms before distributing a closed-source or commercial build.
