
#include <iostream>
#include <string>
#include <cstring>

#include "../common/BridgeProtocol.h"
#include "../common/SharedAudio.h"

#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"

int main(int argc, char* argv[])
{
    std::cout << "C5 VST3 Bridge Host\n";

    if (argc < 2)
    {
        std::cout << "Usage: BridgeHost.exe plugin.vst3\n";
        return 1;
    }

    std::string error;
    auto module = VST3::Hosting::Module::create(argv[1], error);

    if (!module)
    {
        std::cerr << error << '\n';
        return 1;
    }

    Steinberg::Vst::HostApplication hostApp;

    Steinberg::Vst::PluginContextFactory::instance()
        .setPluginContext(&hostApp);

    auto factory = module->getFactory();

    bool pluginLoaded = false;

    for (const auto& info : factory.classInfos())
    {
        if (info.category() != kVstAudioEffectClass)
            continue;

        std::cout << "Found effect: " << info.name() << '\n';

        Steinberg::Vst::PlugProvider provider(
            factory, info, true);

        if (!provider.initialize())
        {
            std::cerr << "Plugin initialization failed.\n";
            return 1;
        }

        std::cout << "Plugin initialized successfully!\n";
        std::cout << "VST3 component created.\n";

        pluginLoaded = true;
        break;
    }

    if (!pluginLoaded)
    {
        std::cerr << "No audio effect class found.\n";
        return 1;
    }

    C5Bridge::SharedAudio shared;

    if (!shared.Create())
    {
        std::cerr << "Could not create shared audio memory/events.\n";
        return 1;
    }

    std::cout << "Shared memory ready.\n";
    std::cout << "Waiting for wrapper requests...\n";

    auto* buffer = shared.Get();

    while (true)
    {
        if (!shared.WaitForRequest())
            continue;

        if (buffer->header.version != C5Bridge::PROTOCOL_VERSION)
        {
            std::cerr << "Protocol version mismatch.\n";
            shared.SendResponse();
            continue;
        }

        auto message =
            static_cast<C5Bridge::MessageType>(buffer->header.message);

        if (message == C5Bridge::MessageType::Shutdown)
        {
            shared.SendResponse();
            break;
        }

        if (message != C5Bridge::MessageType::ProcessAudio)
        {
            shared.SendResponse();
            continue;
        }

        uint32_t frames = buffer->header.frameCount;
        uint32_t inputs = buffer->header.inputChannels;
        uint32_t outputs = buffer->header.outputChannels;

        if (frames > C5Bridge::MAX_FRAMES ||
            inputs > C5Bridge::MAX_CHANNELS ||
            outputs > C5Bridge::MAX_CHANNELS)
        {
            std::memset(buffer->output, 0, sizeof(buffer->output));
            shared.SendResponse();
            continue;
        }

        // Temporary audio passthrough test.
        // The next step will replace this with actual VST3 processing.
        for (uint32_t channel = 0; channel < outputs; ++channel)
        {
            for (uint32_t frame = 0; frame < frames; ++frame)
            {
                buffer->output[channel][frame] =
                    channel < inputs
                    ? buffer->input[channel][frame]
                    : 0.0f;
            }
        }

        shared.SendResponse();
    }

    std::cout << "Bridge Host shutting down.\n";
    return 0;
}
