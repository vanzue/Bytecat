#pragma once
#include <windows.media.control.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>
#pragma comment(lib,"runtimeobject.lib")

// A read-only SMTC snapshot on the existing one-second timer. Never open an
// audio stream, query metadata, or request transport controls.
struct MediaPlayback {
    using Manager=ABI::Windows::Media::Control::IGlobalSystemMediaTransportControlsSessionManager;
    using Request=ABI::Windows::Foundation::IAsyncOperation<ABI::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionManager*>;
    Microsoft::WRL::ComPtr<Manager> manager;
    Microsoft::WRL::ComPtr<Request> pending;
    ULONGLONG retryAt=0;
    bool initialized=false;

    void stop(){
        pending.Reset();
        manager.Reset();
        if(initialized){RoUninitialize();initialized=false;}
    }
    bool poll(ULONGLONG now){
        using namespace ABI::Windows::Media::Control;
        using Microsoft::WRL::ComPtr;
        if(now<retryAt)return false;
        auto fail=[&](){pending.Reset();manager.Reset();retryAt=now+60000;return false;};
        if(!initialized){
            if(FAILED(RoInitialize(RO_INIT_MULTITHREADED)))return fail();
            initialized=true;
        }
        if(!manager){
            if(!pending){
                ComPtr<IGlobalSystemMediaTransportControlsSessionManagerStatics> factory;
                auto id=Microsoft::WRL::Wrappers::HStringReference(
                    RuntimeClass_Windows_Media_Control_GlobalSystemMediaTransportControlsSessionManager);
                if(FAILED(RoGetActivationFactory(id.Get(),IID_PPV_ARGS(&factory))) ||
                   FAILED(factory->RequestAsync(&pending)) || !pending)return fail();
            }
            ComPtr<ABI::Windows::Foundation::IAsyncInfo> info;
            AsyncStatus status{};
            if(FAILED(pending.As(&info)) || FAILED(info->get_Status(&status)))return fail();
            if(status==AsyncStatus::Started)return false;
            if(status!=AsyncStatus::Completed || FAILED(pending->GetResults(&manager)) || !manager)return fail();
            pending.Reset();
        }
        ComPtr<ABI::Windows::Foundation::Collections::IVectorView<GlobalSystemMediaTransportControlsSession*>> sessions;
        unsigned count=0;
        if(FAILED(manager->GetSessions(&sessions)) || !sessions || FAILED(sessions->get_Size(&count)))return fail();
        for(unsigned n=0;n<count;n++){
            ComPtr<IGlobalSystemMediaTransportControlsSession> session;
            ComPtr<IGlobalSystemMediaTransportControlsSessionPlaybackInfo> playback;
            GlobalSystemMediaTransportControlsSessionPlaybackStatus status{};
            if(SUCCEEDED(sessions->GetAt(n,&session)) && session &&
               SUCCEEDED(session->GetPlaybackInfo(&playback)) && playback &&
               SUCCEEDED(playback->get_PlaybackStatus(&status)) &&
               status==GlobalSystemMediaTransportControlsSessionPlaybackStatus_Playing)return true;
        }
        return false;
    }
};
