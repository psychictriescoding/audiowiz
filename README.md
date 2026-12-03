# Audio Wiz

**Audio Wiz**  
*(made by p$ychic)*

A transparent VST3 broadcast send for FL Studio on Windows. Place it at the end of the Master chain. It leaves FL Studio's normal output path alone and sends a separate copy to a selected Windows audio output endpoint.

## Important: a virtual cable is required

A VST3 plugin cannot create a Windows audio device or make OBS/Discord discover a new input by itself. Install a virtual audio cable such as [VB-Audio Virtual Cable](https://vb-audio.com/Cable/) first.

Signal path:

```text
FL Studio Master
   ├── normal output → audio interface → headphones / speakers
   └── Audio Wiz send → VB-CABLE Input → VB-CABLE Output → OBS / Discord
```

In OBS or Discord, select the virtual cable's recording endpoint (usually **CABLE Output**) as the audio input. Keep your interface as FL Studio's normal audio device. Do not monitor the virtual cable back into the FL master; that can create a feedback loop.

## Controls

- **Broadcast Destination:** choose a Windows output endpoint. For VB-CABLE, select **CABLE Input**.
- **Device Buffer:** 128, 256, 512, or 1024 samples. Start at 256; raise it if you hear crackles or dropouts.
- **Send Trim:** adjust the level sent to the virtual cable without changing the FL Studio master output.
- **Send Audio:** enables/disables the copy sent to the selected endpoint.
- **Connect:** opens the selected output endpoint. Sending is off by default.

The plugin is a transparent utility, not a compressor or limiter. It adds no intentional DSP lookahead or plug-in latency. Actual buffering and delay depend on the selected Windows endpoint and driver. A bounded 4096-sample lock-free queue separates the FL audio callback from the virtual-device callback; samples are dropped rather than blocking the DAW if the queue fills.

## Build

Requires CMake 3.22+, a C++20 compiler, and internet access for CMake to fetch JUCE 8.0.6.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target AudioWiz_VST3
```

The VST3 bundle is generated under `build/AudioWiz_artefacts/Release/VST3/`. A Windows GitHub Actions workflow builds the VST3 and publishes it as an artifact on pushes and pull requests.

## Licensing

This project currently uses JUCE 8. JUCE is dual-licensed under the AGPLv3 or a commercial license. Review JUCE's licensing terms before distributing a closed-source or commercial build. The Audio Wiz source in this repository is not a substitute for a JUCE commercial license.

## Validation still required

The plugin opens a separate shared-mode audio endpoint from inside the VST. Compatibility varies by Windows driver and DAW host. Test with the exact interface driver and virtual cable before relying on it for a live stream. If a driver refuses a second shared-mode endpoint, use a virtual audio mixer/device or an OBS ASIO capture route instead.
