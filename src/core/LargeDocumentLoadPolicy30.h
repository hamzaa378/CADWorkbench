#pragma once
// Sprint30 bounded load preflight. This does not make SceneDocument lazy; it
// verifies declared size, incremental reads and cancellation before invoking
// the existing native document parser. Outputs remain unchanged on failure.
#include <cstddef>
#include <string>
namespace cad::large30 {
struct State {std::size_t expectedBytes=0,readBytes=0,chunks=0;bool complete=false;};
inline bool begin(std::size_t expectedBytes,std::size_t userCap,State* output,
                  std::string* error=nullptr){
    if(!output||expectedBytes==0||userCap==0||expectedBytes>userCap||
       expectedBytes>512ULL*1024*1024){
        if(error)*error="Saved document exceeds supported size or user memory cap.";
        return false;
    }
    *output={expectedBytes,0,0,false};if(error){error->clear();}
    return true;
}
inline bool acceptChunk(State* state,std::size_t bytes,bool cancelled,
                        std::string* error=nullptr){
    if(!state||state->complete||cancelled||bytes==0||
       bytes>state->expectedBytes-state->readBytes){
        if(error)*error="Load cancelled or file changed during bounded read.";
        return false;
    }
    state->readBytes+=bytes;++state->chunks;
    if(error){error->clear();}
    return true;
}
inline bool finish(State* state,std::string* error=nullptr){
    if(!state||state->complete||state->readBytes!=state->expectedBytes){
        if(error){*error="Incomplete saved-document read.";}
        return false;
    }
    state->complete=true;if(error){error->clear();}
    return true;
}
} // namespace cad::large30
