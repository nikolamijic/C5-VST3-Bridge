#include <iostream>
#include <string>
#include "../common/BridgeProtocol.h"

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
        return 0;
    }

    std::cout << "Requested plugin: " << argv[1] << std::endl;
    std::cout << "Host initialized." << std::endl;

    return 0;
}
