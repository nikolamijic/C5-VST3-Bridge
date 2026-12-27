#include "again.h"
#include "againcids.h"
#include "againparamids.h"

#include "../../common/SharedAudio.h"

#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"
#include "pluginterfaces/vst/vstpresetkeys.h"

#include "base/source/fstreamer.h"
#include "public.sdk/source/vst/vsthelpers.h"

#include <cstdio>
#include <cstring>
#include <algorithm>

namespace Steinberg {
namespace Vst {

static C5Bridge::SharedAudio gSharedAudio;
static bool gSharedConnected = false;

AGain::AGain()
{
    setControllerClass(AGainControllerUID);
}

AGain::~AGain()
{
}

tresult PLUGIN_API AGain::initialize(FUnknown* context)
{
    tresult result = AudioEffect::initialize(context);

    if (result != kResultOk)
        return result;

    addAudioInput(STR16("Stereo In"), SpeakerArr::kStereo);
    addAudioOutput(STR16("Stereo Out"), SpeakerArr::kStereo);
    addEventInput(STR16("Event In"), 1);

    gSharedConnected = gSharedAudio.Open();

    return kResultOk;
}

tresult PLUGIN_API AGain::terminate()
{
    return AudioEffect::terminate();
}

tresult PLUGIN_API AGain::setActive(TBool state)
{
    fVuPPMOld = 0.f;
    return AudioEffect::setActive(state);
}

tresult PLUGIN_API AGain::process(ProcessData& data)
{
    // Consume parameter changes.
    if (data.inputParameterChanges)
    {
        int32 parameterCount =
            data.inputParameterChanges->getParameterCount();

        for (int32 i = 0; i < parameterCount; ++i)
        {
            IParamValueQueue* queue =
                data.inputParameterChanges->getParameterData(i);

            if (!queue)
                continue;

            int32 pointCount = queue->getPointCount();

            if (pointCount <= 0)
                continue;

            for (int32 p = 0; p < pointCount; ++p)
            {
                int32 sampleOffset = 0;
                ParamValue value = 0.0;

                if (queue->getPoint(
                    p, sampleOffset, value) != kResultTrue)
                    continue;

                switch (queue->getParameterId())
                {
                    case kGainId:
                        fGain = static_cast<float>(value);
                        break;

                    case kBypassId:
                        bBypass = value >= 0.5;
                        break;

                    default:
                        break;
                }
            }
        }
    }

    if (data.numInputs == 0 || data.numOutputs == 0)
        return kResultOk;

    int32 frames = data.numSamples;

    if (frames <= 0)
        return kResultOk;

    int32 channels = std::min<int32>(
        data.inputs[0].numChannels,
        data.outputs[0].numChannels
    );

    if (channels <= 0 ||
        channels > static_cast<int32>(C5Bridge::MAX_CHANNELS))
        return kResultFalse;

    auto passthrough = [&](int32 start, int32 count)
    {
        for (int32 ch = 0; ch < channels; ++ch)
        {
            if (data.symbolicSampleSize == kSample32)
            {
                std::memcpy(
                    data.outputs[0].channelBuffers32[ch] + start,
                    data.inputs[0].channelBuffers32[ch] + start,
                    count * sizeof(float)
                );
            }
            else
            {
                std::memcpy(
                    data.outputs[0].channelBuffers64[ch] + start,
                    data.inputs[0].channelBuffers64[ch] + start,
                    count * sizeof(double)
                );
            }
        }
    };

    if (bBypass)
    {
        passthrough(0, frames);
        return kResultOk;
    }

    if (!gSharedConnected)
        gSharedConnected = gSharedAudio.Open();

    if (!gSharedConnected)
    {
        passthrough(0, frames);
        return kResultOk;
    }

    auto* buffer = gSharedAudio.Get();

    if (!buffer)
    {
        passthrough(0, frames);
        return kResultOk;
    }

    int32 processed = 0;

    while (processed < frames)
    {
        int32 chunk = std::min<int32>(
            frames - processed,
            static_cast<int32>(C5Bridge::MAX_FRAMES)
        );

        buffer->header.version = C5Bridge::PROTOCOL_VERSION;
        buffer->header.message =
            static_cast<uint32_t>(
                C5Bridge::MessageType::ProcessAudio
            );

        buffer->header.frameCount =
            static_cast<uint32_t>(chunk);

        buffer->header.inputChannels =
            static_cast<uint32_t>(channels);

        buffer->header.outputChannels =
            static_cast<uint32_t>(channels);

        buffer->header.sampleRate =
            static_cast<uint32_t>(processSetup.sampleRate);

        if (data.symbolicSampleSize == kSample32)
        {
            for (int32 ch = 0; ch < channels; ++ch)
            {
                std::memcpy(
                    buffer->input[ch],
                    data.inputs[0].channelBuffers32[ch] + processed,
                    chunk * sizeof(float)
                );
            }
        }
        else
        {
            for (int32 ch = 0; ch < channels; ++ch)
            {
                double* input =
                    data.inputs[0].channelBuffers64[ch] + processed;

                for (int32 i = 0; i < chunk; ++i)
                {
                    buffer->input[ch][i] =
                        static_cast<float>(input[i]);
                }
            }
        }

        if (!gSharedAudio.SendRequest() ||
            !gSharedAudio.WaitForResponse(1000))
        {
            passthrough(processed, frames - processed);
            return kResultOk;
        }

        if (data.symbolicSampleSize == kSample32)
        {
            for (int32 ch = 0; ch < channels; ++ch)
            {
                std::memcpy(
                    data.outputs[0].channelBuffers32[ch] + processed,
                    buffer->output[ch],
                    chunk * sizeof(float)
                );
            }
        }
        else
        {
            for (int32 ch = 0; ch < channels; ++ch)
            {
                double* output =
                    data.outputs[0].channelBuffers64[ch] + processed;

                for (int32 i = 0; i < chunk; ++i)
                {
                    output[i] =
                        static_cast<double>(buffer->output[ch][i]);
                }
            }
        }

        processed += chunk;
    }

    data.outputs[0].silenceFlags = 0;

    return kResultOk;
}

tresult AGain::receiveText(const char* text)
{
    fprintf(stderr, "[C5Bridge] received: %s\n", text);
    return kResultOk;
}

tresult PLUGIN_API AGain::setState(IBStream* state)
{
    IBStreamer streamer(state, kLittleEndian);

    float savedGain = 0.f;
    float savedGainReduction = 0.f;
    int32 savedBypass = 0;

    if (!streamer.readFloat(savedGain))
        return kResultFalse;

    if (!streamer.readFloat(savedGainReduction))
        return kResultFalse;

    if (!streamer.readInt32(savedBypass))
        return kResultFalse;

    fGain = savedGain;
    fGainReduction = savedGainReduction;
    bBypass = savedBypass > 0;

    return kResultOk;
}

tresult PLUGIN_API AGain::getState(IBStream* state)
{
    IBStreamer streamer(state, kLittleEndian);

    streamer.writeFloat(fGain);
    streamer.writeFloat(fGainReduction);
    streamer.writeInt32(bBypass ? 1 : 0);

    return kResultOk;
}

tresult PLUGIN_API AGain::setupProcessing(ProcessSetup& newSetup)
{
    currentProcessMode = newSetup.processMode;
    return AudioEffect::setupProcessing(newSetup);
}

tresult PLUGIN_API AGain::setBusArrangements(
    SpeakerArrangement* inputs,
    int32 numIns,
    SpeakerArrangement* outputs,
    int32 numOuts)
{
    if (numIns != 1 || numOuts != 1)
        return kResultFalse;

    int32 inChannels =
        SpeakerArr::getChannelCount(inputs[0]);

    int32 outChannels =
        SpeakerArr::getChannelCount(outputs[0]);

    if (inChannels != outChannels ||
        inChannels < 1 ||
        inChannels > static_cast<int32>(C5Bridge::MAX_CHANNELS))
        return kResultFalse;

    getAudioInput(0)->setArrangement(inputs[0]);
    getAudioOutput(0)->setArrangement(outputs[0]);

    return kResultOk;
}

tresult PLUGIN_API AGain::canProcessSampleSize(int32 symbolicSampleSize)
{
    return (symbolicSampleSize == kSample32 ||
            symbolicSampleSize == kSample64)
        ? kResultTrue
        : kResultFalse;
}

tresult PLUGIN_API AGain::notify(IMessage* message)
{
    if (!message)
        return kInvalidArgument;

    return AudioEffect::notify(message);
}

} // namespace Vst
} // namespace Steinberg