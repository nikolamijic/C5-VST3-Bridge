#pragma once

#include <cstdint>

namespace C5Bridge
{
    constexpr uint32_t PROTOCOL_VERSION = 1;
    constexpr uint32_t MAX_CHANNELS = 16;
    constexpr uint32_t MAX_FRAMES = 2048;
    constexpr uint32_t MAX_PARAMETERS = 2048;

    enum class MessageType : uint32_t
    {
        None,
        LoadPlugin,
        ProcessAudio,
        SetParameter,
        MidiEvent,
        Shutdown
    };

    struct AudioHeader
    {
        uint32_t version;
        uint32_t message;
        uint32_t sampleRate;
        uint32_t frameCount;
        uint32_t inputChannels;
        uint32_t outputChannels;
    };

    struct ParameterMessage
    {
        uint32_t parameterId;
        float value;
    };

    struct MidiMessage
    {
        uint32_t sampleOffset;
        uint8_t data[3];
        uint8_t size;
    };
}
