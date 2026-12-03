#pragma once
#include <cstdint>
#ifdef _WIN32
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

class SharedAudioRing final
{
public:
 static constexpr int capacityFrames=65536;
 SharedAudioRing()=default;
 ~SharedAudioRing();
 SharedAudioRing(const SharedAudioRing&)=delete;
 SharedAudioRing& operator=(const SharedAudioRing&)=delete;
 bool openOrCreate();
 bool openExisting();
 bool isOpen() const noexcept { return state!=nullptr; }
 void setSampleRate(double) noexcept;
 double getSampleRate() const noexcept;
 bool isBridgeAlive() const noexcept;
 void markBridgeAlive() noexcept;
 int write(const float*,const float*,int) noexcept;
 void read(float* const*,int,int) noexcept;
 void discardBufferedAudio() noexcept;
private:
#ifdef _WIN32
 struct alignas(8) SharedState {
  std::uint32_t magic=0,version=0;
  volatile LONG producerLock=0,consumerLock=0;
  alignas(8) volatile LONG64 writeFrame=0,readFrame=0,bridgeHeartbeatMs=0;
  volatile LONG sampleRateMilliHz=0;
  float samples[capacityFrames*2]{};
 };
 HANDLE mapping=nullptr;
 SharedState* state=nullptr;
 static constexpr std::uint32_t expectedMagic=0x41575A31,expectedVersion=1;
 bool mapHandle(HANDLE,bool);
#endif
};
