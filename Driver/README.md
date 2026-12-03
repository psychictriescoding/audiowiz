# Audio Wiz virtual microphone driver — planned component

The VST3 and Bridge app now provide local shared-memory audio transport and a selectable Windows playback endpoint. This supports the OBS workflow described in the root README on supported Windows versions.

This build does not create a Windows recording/microphone endpoint. A user-mode JUCE app cannot register a genuine system-wide microphone endpoint by itself. Discord needs a Windows capture endpoint, so the cable-free Discord workflow still requires an Audio Wiz virtual audio driver.

Remaining driver work:
- Build a Windows audio driver with the Windows Driver Kit, based on Microsoft's SysVAD virtual audio driver architecture.
- Expose a clearly named Audio Wiz recording endpoint and a render endpoint used by the Bridge.
- Implement synchronized transport, sample-rate negotiation, and clock-drift handling.
- Package a signed driver with installer/uninstaller and device cleanup.
- Test installation/removal on clean Windows 10/11 systems and confirm Discord sees the capture endpoint.

No unsigned or placeholder driver is shipped. Test-signed drivers are not suitable for normal distribution. Until the driver is implemented and properly packaged, Discord users still need VB-CABLE or another virtual microphone device.

References:
- https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/virtual-audio-devices
- https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/sample-audio-drivers
