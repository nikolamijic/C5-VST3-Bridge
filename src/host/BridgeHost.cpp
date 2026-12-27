#include <iostream>
#include <string>

#include "../common/BridgeProtocol.h"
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

        return 0;
    }

    std::cerr << "No audio effect class found.\n";
    return 1;
}