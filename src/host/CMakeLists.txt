if(CMAKE_SIZEOF_VOID_P EQUAL 8)

    add_executable(BridgeHost
        BridgeHost.cpp
        ${CMAKE_SOURCE_DIR}/external/vst3sdk/public.sdk/source/vst/hosting/module_win32.cpp
        ${CMAKE_SOURCE_DIR}/external/vst3sdk/public.sdk/source/vst/hosting/plugprovider.cpp
    )

    target_compile_features(BridgeHost PRIVATE cxx_std_17)

    target_include_directories(BridgeHost PRIVATE
        ${CMAKE_SOURCE_DIR}/external/vst3sdk
    )

    target_link_libraries(BridgeHost PRIVATE
        sdk
        sdk_hosting
    )

endif()