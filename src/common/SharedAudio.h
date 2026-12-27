
#pragma once

#include <windows.h>
#include <cstdint>
#include <cstring>

#include "BridgeProtocol.h"

namespace C5Bridge
{
    constexpr const char* SHARED_MEMORY_NAME =
        "Local\\C5VST3Bridge_Audio";

    constexpr const char* REQUEST_EVENT_NAME =
        "Local\\C5VST3Bridge_Request";

    constexpr const char* RESPONSE_EVENT_NAME =
        "Local\\C5VST3Bridge_Response";

    struct SharedAudioBuffer
    {
        AudioHeader header;
        float input[MAX_CHANNELS][MAX_FRAMES];
        float output[MAX_CHANNELS][MAX_FRAMES];
    };

    class SharedAudio
    {
    public:
        ~SharedAudio()
        {
            Close();
        }

        bool Create()
        {
            mapping = CreateFileMappingA(
                INVALID_HANDLE_VALUE, nullptr,
                PAGE_READWRITE, 0,
                sizeof(SharedAudioBuffer),
                SHARED_MEMORY_NAME
            );

            if (!mapping)
                return false;

            bool existed = GetLastError() == ERROR_ALREADY_EXISTS;

            buffer = static_cast<SharedAudioBuffer*>(
                MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS,
                              0, 0, sizeof(SharedAudioBuffer))
            );

            if (!buffer)
                return false;

            if (!existed)
                std::memset(buffer, 0, sizeof(SharedAudioBuffer));

            requestEvent = CreateEventA(
                nullptr, FALSE, FALSE, REQUEST_EVENT_NAME
            );

            responseEvent = CreateEventA(
                nullptr, FALSE, FALSE, RESPONSE_EVENT_NAME
            );

            return requestEvent && responseEvent;
        }

        bool Open()
        {
            mapping = OpenFileMappingA(
                FILE_MAP_ALL_ACCESS, FALSE, SHARED_MEMORY_NAME
            );

            if (!mapping)
                return false;

            buffer = static_cast<SharedAudioBuffer*>(
                MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS,
                              0, 0, sizeof(SharedAudioBuffer))
            );

            if (!buffer)
                return false;

            requestEvent = OpenEventA(
                EVENT_MODIFY_STATE | SYNCHRONIZE,
                FALSE, REQUEST_EVENT_NAME
            );

            responseEvent = OpenEventA(
                EVENT_MODIFY_STATE | SYNCHRONIZE,
                FALSE, RESPONSE_EVENT_NAME
            );

            return requestEvent && responseEvent;
        }

        bool WaitForRequest(DWORD timeout = INFINITE)
        {
            return requestEvent &&
                WaitForSingleObject(requestEvent, timeout) == WAIT_OBJECT_0;
        }

        bool WaitForResponse(DWORD timeout = INFINITE)
        {
            return responseEvent &&
                WaitForSingleObject(responseEvent, timeout) == WAIT_OBJECT_0;
        }

        bool SendRequest()
        {
            return requestEvent && SetEvent(requestEvent);
        }

        bool SendResponse()
        {
            return responseEvent && SetEvent(responseEvent);
        }

        SharedAudioBuffer* Get()
        {
            return buffer;
        }

        void Close()
        {
            if (requestEvent)
            {
                CloseHandle(requestEvent);
                requestEvent = nullptr;
            }

            if (responseEvent)
            {
                CloseHandle(responseEvent);
                responseEvent = nullptr;
            }

            if (buffer)
            {
                UnmapViewOfFile(buffer);
                buffer = nullptr;
            }

            if (mapping)
            {
                CloseHandle(mapping);
                mapping = nullptr;
            }
        }

    private:
        HANDLE mapping = nullptr;
        HANDLE requestEvent = nullptr;
        HANDLE responseEvent = nullptr;
        SharedAudioBuffer* buffer = nullptr;
    };
}
