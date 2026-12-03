# Audio Wiz

A low-latency VST3 broadcast-output utility for FL Studio on Windows.

Project scaffold is being built on a dedicated feature branch. The intended workflow is to keep FL Studio's normal master monitoring intact while sending a separate copy of the master signal to a selected virtual audio endpoint (for example, VB-CABLE Input) for OBS/Discord capture.

A VST3 cannot create a Windows audio device by itself. A virtual audio endpoint such as VB-Audio Cable must be installed separately.
