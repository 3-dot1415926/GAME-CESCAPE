
#include "GameSound.h"
#include <windows.h>
#include <mmsystem.h>
#include <iostream>
#include <cstdio>
#include <vector>
#include <cmath>
#include <string>
#pragma comment(lib, "winmm.lib")

namespace gameModule{

using std::string;
using BasicStructs::WAVData;

// ---------- WAV 播放器 ----------

WAVPlayer::WAVPlayer() {
    InitializeCriticalSection(&cs_); 
}

WAVPlayer::~WAVPlayer() {
    WaitAll();
    DeleteCriticalSection(&cs_);
}

// 播放音频，循环 loopCount 次，音量 0.0~1.0
void WAVPlayer::Play(const WAVData& wav, int loopCount, double volume) {
    if (!wav.valid || loopCount <= 0) return;
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;
    // 生成音量调整后的数据副本（使用 vector 自动管理）
    std::vector<char> adjusted = wav.data; // 拷贝原数据
    if (volume < 1.0f) {
        AdjustVolume(adjusted.data(), adjusted.size(), volume);
    }

    PlayContext* ctx = new PlayContext;
    ctx->data = std::move(adjusted);       // 转移所有权
    ctx->format = wav.format;
    ctx->loopCount = loopCount;
    ctx->stop = false;
    ctx->hBufferDoneEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
    ctx->hThreadDoneEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    HANDLE hThread = CreateThread(NULL, 0, PlayThread, ctx, 0, NULL);
    if (hThread) {
        ctx->hThread = hThread;
        EnterCriticalSection(&cs_);
        contexts_.push_back(ctx);
        LeaveCriticalSection(&cs_);
    }
    else {
        CloseHandle(ctx->hBufferDoneEvent);
        CloseHandle(ctx->hThreadDoneEvent);
        delete ctx;  // ctx->data 自动释放
    }
}

void WAVPlayer::WaitAll() {
    std::vector<PlayContext*> copy;
    EnterCriticalSection(&cs_);
    copy = contexts_;
    contexts_.clear();
    LeaveCriticalSection(&cs_);

    for (auto* ctx : copy) {
        WaitForSingleObject(ctx->hThreadDoneEvent, INFINITE);
        CloseHandle(ctx->hThread);
        CloseHandle(ctx->hBufferDoneEvent);
        CloseHandle(ctx->hThreadDoneEvent);
        delete ctx;   // ctx->data 自动释放
    }
}

DWORD WINAPI WAVPlayer::PlayThread(LPVOID param) {
    PlayContext* ctx = static_cast<PlayContext*>(param);
    HWAVEOUT hWaveOut = NULL;
    MMRESULT mmr = waveOutOpen(&hWaveOut, WAVE_MAPPER, &ctx->format,
                                (DWORD_PTR)WaveOutProc, (DWORD_PTR)ctx,
                                CALLBACK_FUNCTION);
    if (mmr != MMSYSERR_NOERROR) {
        SetEvent(ctx->hThreadDoneEvent);
        return 1;
    }

    WAVEHDR waveHdr = {};
    waveHdr.lpData = ctx->data.data();
    waveHdr.dwBufferLength = static_cast<DWORD>(ctx->data.size());
    waveHdr.dwFlags = 0;
    mmr = waveOutPrepareHeader(hWaveOut, &waveHdr, sizeof(WAVEHDR));
    if (mmr != MMSYSERR_NOERROR) {
        waveOutClose(hWaveOut);
        SetEvent(ctx->hThreadDoneEvent);
        return 1;
    }

    for (int i = 0; i < ctx->loopCount && !ctx->stop; ++i) {
        mmr = waveOutWrite(hWaveOut, &waveHdr, sizeof(WAVEHDR));
        if (mmr != MMSYSERR_NOERROR) break;
        WaitForSingleObject(ctx->hBufferDoneEvent, INFINITE);
        waveHdr.dwFlags = 0;
        waveHdr.dwLoops = 0;
    }

    waveOutUnprepareHeader(hWaveOut, &waveHdr, sizeof(WAVEHDR));
    waveOutClose(hWaveOut);
    SetEvent(ctx->hThreadDoneEvent);
    return 0;
}

void CALLBACK WAVPlayer::WaveOutProc(HWAVEOUT, UINT uMsg, DWORD_PTR dwInstance, DWORD_PTR, DWORD_PTR) {
    if (uMsg == WOM_DONE) {
        PlayContext* ctx = reinterpret_cast<PlayContext*>(dwInstance);
        SetEvent(ctx->hBufferDoneEvent);
    }
}

void WAVPlayer::AdjustVolume(char* buffer, DWORD size, double vol) {
    short* samples = reinterpret_cast<short*>(buffer);
    DWORD sampleCount = size / sizeof(short);
    for (DWORD i = 0; i < sampleCount; ++i) {
        int val = static_cast<int>(samples[i] * vol);
        if (val < -32768) val = -32768;
        if (val > 32767) val = 32767;
        samples[i] = static_cast<short>(val);
    }
}

} // namespace gameModule