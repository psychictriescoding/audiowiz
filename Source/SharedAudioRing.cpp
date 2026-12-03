#include "SharedAudioRing.h"
#include <algorithm>
#include <cstring>
#ifdef _WIN32
namespace {
 constexpr wchar_t mappingName[]=L"Local\\AudioWiz.SharedAudio.v1";
 constexpr LONG64 heartbeatTimeoutMs=2000;
 constexpr LONG64 ringCapacity=SharedAudioRing::capacityFrames;
 LONG64 readCounter(volatile LONG64* p) noexcept { return InterlockedCompareExchange64(p,0,0); }
}
SharedAudioRing::~SharedAudioRing(){ if(state) UnmapViewOfFile(state); if(mapping) CloseHandle(mapping); }
bool SharedAudioRing::mapHandle(HANDLE h,bool initialize){
 if(!h) return false;
 auto* p=static_cast<SharedState*>(MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,sizeof(SharedState)));
 if(!p){ CloseHandle(h); return false; }
 if(initialize){ ZeroMemory(p,sizeof(SharedState)); p->magic=expectedMagic; p->version=expectedVersion; }
 else if(p->magic!=expectedMagic||p->version!=expectedVersion){ UnmapViewOfFile(p); CloseHandle(h); return false; }
 mapping=h; state=p; return true;
}
bool SharedAudioRing::openOrCreate(){
 if(state) return true;
 HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,(DWORD)sizeof(SharedState),mappingName);
 if(!h) return false;
 return mapHandle(h,GetLastError()!=ERROR_ALREADY_EXISTS);
}
bool SharedAudioRing::openExisting(){ if(state) return true; return mapHandle(OpenFileMappingW(FILE_MAP_ALL_ACCESS,FALSE,mappingName),false); }
void SharedAudioRing::setSampleRate(double r) noexcept { if(state&&r>0) InterlockedExchange(&state->sampleRateMilliHz,(LONG)(r*1000.0)); }
double SharedAudioRing::getSampleRate() const noexcept {
 if(!state) return 0.0;
 return (double)InterlockedCompareExchange(const_cast<volatile LONG*>(&state->sampleRateMilliHz),0,0)/1000.0;
}
bool SharedAudioRing::isBridgeAlive() const noexcept {
 if(!state) return false;
 auto beat=readCounter(&state->bridgeHeartbeatMs),now=(LONG64)GetTickCount64();
 return beat>0&&now>=beat&&(now-beat)<heartbeatTimeoutMs;
}
void SharedAudioRing::markBridgeAlive() noexcept { if(state) InterlockedExchange64(&state->bridgeHeartbeatMs,(LONG64)GetTickCount64()); }
int SharedAudioRing::write(const float* l,const float* r,int frames) noexcept {
 if(!state||!l||!r||frames<=0||InterlockedCompareExchange(&state->producerLock,1,0)!=0) return 0;
 auto w=readCounter(&state->writeFrame),rd=readCounter(&state->readFrame);
 auto freeFrames=std::max<LONG64>(0,ringCapacity-(w-rd));
 int accepted=(int)std::min<LONG64>(frames,freeFrames);
 for(int i=0;i<accepted;++i){ auto slot=(int)((w+i)%ringCapacity); state->samples[slot*2]=l[i]; state->samples[slot*2+1]=r[i]; }
 if(accepted) InterlockedExchange64(&state->writeFrame,w+accepted);
 InterlockedExchange(&state->producerLock,0); return accepted;
}
void SharedAudioRing::discardBufferedAudio() noexcept {
 if(!state||InterlockedCompareExchange(&state->consumerLock,1,0)!=0) return;
 const auto latestWrite=readCounter(&state->writeFrame);
 InterlockedExchange64(&state->readFrame,latestWrite);
 InterlockedExchange(&state->consumerLock,0);
}
void SharedAudioRing::read(float* const* out,int channels,int frames) noexcept {
 if(!out||frames<=0) return;
 for(int c=0;c<channels;++c) if(out[c]) std::memset(out[c],0,(size_t)frames*sizeof(float));
 if(!state||channels<=0||InterlockedCompareExchange(&state->consumerLock,1,0)!=0) return;
 auto rd=readCounter(&state->readFrame),w=readCounter(&state->writeFrame);
 int n=(int)std::min<LONG64>(frames,std::max<LONG64>(0,w-rd));
 for(int i=0;i<n;++i){
  auto slot=(int)((rd+i)%ringCapacity); float l=state->samples[slot*2],r=state->samples[slot*2+1];
  if(channels==1&&out[0]) out[0][i]=(l+r)*0.5f;
  else { if(out[0]) out[0][i]=l; if(channels>1&&out[1]) out[1][i]=r; }
 }
 if(n) InterlockedExchange64(&state->readFrame,rd+n);
 InterlockedExchange(&state->consumerLock,0);
}
#else
SharedAudioRing::~SharedAudioRing()=default;
bool SharedAudioRing::openOrCreate(){return false;} bool SharedAudioRing::openExisting(){return false;}
void SharedAudioRing::setSampleRate(double) noexcept{} double SharedAudioRing::getSampleRate() const noexcept{return 0;}
bool SharedAudioRing::isBridgeAlive() const noexcept{return false;} void SharedAudioRing::markBridgeAlive() noexcept{}
int SharedAudioRing::write(const float*,const float*,int) noexcept{return 0;} void SharedAudioRing::read(float* const*,int,int) noexcept{} void SharedAudioRing::discardBufferedAudio() noexcept{}
#endif
