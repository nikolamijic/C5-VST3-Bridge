#include <iostream>
#include <string>

#include "../common/BridgeProtocol.h"
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"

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

    auto classes = module->getFactory().classInfos();

    for (const auto& info : classes)
    {
std::cout << "Plugin: " << info.name()
          << " | Category: " << info.category() << '\n';
    }

    std::cout << "Module loaded successfully.\n";
    return 0;
}