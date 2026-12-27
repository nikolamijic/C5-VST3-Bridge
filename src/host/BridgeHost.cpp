#include <iostream>
#include <string>

#include "../common/BridgeProtocol.h"
#include "public.sdk/source/vst/hosting/module.h"

int main(int argc, char* argv[])
{
    std::cout << "C5 VST3 Bridge Host" << std::endl;
    std::cout << "Architecture: 64-bit target" << std::endl;
    std::cout << "Protocol version: "
              << C5Bridge::PROTOCOL_VERSION << std::endl;

    if (argc < 2)
    {
        std::cout << "Usage: BridgeHost.exe plugin.vst3"
                  << std::endl;
        return 1;
    }

    std::string pluginPath = argv[1];
    std::string error;

    std::cout << "Loading plugin: "
              << pluginPath << std::endl;

    auto module = VST3::Hosting::Module::create(
        pluginPath, error);

    if (!module)
    {
        std::cerr << "Failed to load VST3 plugin:"
                  << std::endl;
        std::cerr << error << std::endl;
        return 1;
    }

    std::cout << "Plugin module loaded successfully!"
              << std::endl;

    std::cout << "Plugin name: "
              << module->getName() << std::endl;

    std::cout << "Plugin path: "
              << module->getPath() << std::endl;

    auto classes = module->getFactory().classInfos();

    std::cout << "Plugin classes: "
              << classes.size() << std::endl;

    for (const auto& pluginClass : classes)
    {
        std::cout << " - "
                  << pluginClass.name()
                  << std::endl;
    }

    return 0;
}