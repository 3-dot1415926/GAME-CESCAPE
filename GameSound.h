//音频

#ifndef GAMESOUND_H
#define GAMESOUND_H

#include "file_reader.h"

namespace gameModule{
    
class WAVPlayer {
    using WAVData = BasicStructs::WAVData;
public:
    WAVPlayer();
    ~WAVPlayer();
    void Play(const WAVData& wav, int loopCount, double volume = 1.0);
    void WaitAll();
private:
    struct PlayContext {
        std::vector<char> data;      // 音频数据副本
        WAVEFORMATEX format;
        int loopCount;
        bool stop;
        HANDLE hThread;
        HANDLE hBufferDoneEvent;
        HANDLE hThreadDoneEvent;
    };

    std::vector<PlayContext*> contexts_;
    CRITICAL_SECTION cs_;

    static DWORD WINAPI PlayThread(LPVOID param);
    static void CALLBACK WaveOutProc(HWAVEOUT, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR, DWORD_PTR);
    static void AdjustVolume(char* buffer, DWORD size, double vol);
};

} // namespace gameModule

#endif