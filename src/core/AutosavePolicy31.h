#pragma once
// Sprint 31: rate-limit automated snapshots while retaining every distinct
// document revision. Decision policy is clock-injected and portable/testable.
#include <cstdint>
#include <string>
namespace cad::autosave31 {
struct State {std::int64_t lastSuccessMs=-1;std::string lastFingerprint;std::uint64_t snapshotCount=0;};
enum class Decision {Snapshot,TooSoon,Unchanged,Invalid};
inline Decision decide(const State& state,std::int64_t nowMs,
                       std::int64_t minimumIntervalMs,
                       const std::string& fingerprint){
    if(nowMs<0||minimumIntervalMs<1000||minimumIntervalMs>3600000||
       fingerprint.empty()||fingerprint.size()>512)return Decision::Invalid;
    if(state.lastSuccessMs>=0){
        if(nowMs<state.lastSuccessMs)return Decision::Invalid;
        if(fingerprint==state.lastFingerprint)return Decision::Unchanged;
        if(nowMs-state.lastSuccessMs<minimumIntervalMs)return Decision::TooSoon;
    }
    return Decision::Snapshot;
}
inline bool acknowledge(State* state,std::int64_t nowMs,
                        const std::string& fingerprint){
    if(!state||nowMs<0||fingerprint.empty()||
       (state->lastSuccessMs>=0&&nowMs<state->lastSuccessMs)||
       state->snapshotCount==UINT64_MAX)return false;
    state->lastSuccessMs=nowMs;state->lastFingerprint=fingerprint;
    ++state->snapshotCount;return true;
}
} // namespace cad::autosave31
