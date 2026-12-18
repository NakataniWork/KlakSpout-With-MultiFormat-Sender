#pragma once

#include "Common.h"
#include "System.h"
#include "Format.h"
#include <vector>

namespace KlakSpout {

// DX11/12 compatible Spout receiver class
class Receiver final
{
public:

    Receiver(const char* name)
      : _name(name) {}

    ~Receiver()
    {
        // D3D11: The shared texture may still be read by the commands that
        // Unity has already submitted (the last Blit). Releasing it before the
        // GPU finishes them makes the GPU fault on some drivers when the
        // texture was created by a D3D12 (D3D11On12) sender, so wait first.
        // No more commands read the textures after the receiver is closed.
        if (!_system->isD3D12 && (_texture || !_retired.empty()))
            WaitForGpuIdleD3D11();
        _retired.clear();
        _texture = nullptr;
    }

    void update()
    {
        if (!_system->isD3D12) CollectRetiredD3D11();

        // Search the Spout name list.
        unsigned int width = 0, height = 0;
        HANDLE handle = nullptr;
        DWORD format = 0;
        auto found = _system->spout
          .CheckSender(_name.c_str(), width, height, handle, format);

        // The sender is not available: drop the texture and try again later.
        if (!found)
        {
            Retire(std::move(_texture));
            _handle = nullptr;
            _width = _height = 0;
            _dxgiFormat = 0;
            _format = Format::Unknown;
            return;
        }

        // Do nothing further if the current texture is still the sender's one.
        if (_texture && _handle == handle && _width == width &&
            _height == height && _dxgiFormat == format) return;

        // The sender has changed its texture: replace ours.
        Retire(std::move(_texture));

        HRESULT hres;

        if (_system->isD3D12)
        {
            // Handle -> D3D12Resource
            WRL::ComPtr<ID3D12Resource> resource;
            hres = _system->getD3D12Device()
              ->OpenSharedHandle(handle, IID_PPV_ARGS(&resource));
            _texture = resource;
        }
        else
        {
            // Handle -> D3D11Resource
            WRL::ComPtr<ID3D11Resource> resource;
            hres = _system->getD3D11Device()
              ->OpenSharedResource(handle, IID_PPV_ARGS(&resource));
            _texture = resource;
        }

        _handle = handle;
        _width = width;
        _height = height;
        _dxgiFormat = format;
        _format = ToFormat(static_cast<DXGI_FORMAT>(format));

        if (FAILED(hres)) LogError("OpenSharedResource", _name, hres);
    }

    // Receiver interop data structure
    // Should match with Klak.Spout.Plugin.ReceiverData (Plugin.cs)
    struct InteropData
    {
        unsigned int width, height;
        Format format;
        void* texture_pointer;
    };

    InteropData getInteropData() const
    {
        return InteropData
          { .width = _width, .height = _height, .format = _format,
            .texture_pointer = _texture.Get() };
    }

private:

    // A texture we have stopped using. Unity may still read it: the main
    // thread notices the new texture pointer a frame or two later, destroys
    // its external texture then, and the last Blit may still be on the GPU.
    struct Retired
    {
        WRL::ComPtr<IUnknown> resource;
        WRL::ComPtr<ID3D11Query> query; // issued when we start waiting for the GPU
        int age = 0;                    // update() calls since it was retired
    };

    // Frames to keep a retired texture before waiting for the GPU. Unity
    // stops reading it within this many frames after the pointer changes.
    static constexpr int MinRetiredAge = 4;

    // Frames after which we stop waiting for Unity to let go of the texture.
    static constexpr int MaxRetiredAge = 120;

    std::string _name;
    HANDLE _handle = nullptr;
    unsigned int _width = 0, _height = 0;
    DWORD _dxgiFormat = 0;
    Format _format = Format::Unknown;
    WRL::ComPtr<IUnknown> _texture;
    std::vector<Retired> _retired;

    void Retire(WRL::ComPtr<IUnknown> resource)
    {
        if (!resource) return;
        // D3D12: unchanged (released right away).
        if (_system->isD3D12) return;
        _retired.push_back(Retired{ std::move(resource) });
    }

    static ULONG RefCount(IUnknown* p)
    {
        p->AddRef();
        return p->Release();
    }

    // Releases the retired textures that nobody reads any more: Unity has let
    // go of them (or we gave up waiting), and the GPU has finished the commands
    // submitted until then.
    void CollectRetiredD3D11()
    {
        if (_retired.empty()) return;

        auto device = _system->getD3D11Device();
        auto ctx = _system->getD3D11Context();

        for (auto it = _retired.begin(); it != _retired.end();)
        {
            auto& r = *it;
            ++r.age;

            if (!r.query)
            {
                auto released = RefCount(r.resource.Get()) == 1;
                if (r.age < MinRetiredAge || (!released && r.age < MaxRetiredAge))
                {
                    ++it;
                    continue;
                }

                D3D11_QUERY_DESC desc = { D3D11_QUERY_EVENT, 0 };
                if (FAILED(device->CreateQuery(&desc, &r.query)))
                {
                    // No way to wait asynchronously: wait here.
                    WaitForGpuIdleD3D11();
                    it = _retired.erase(it);
                    continue;
                }
                ctx->End(r.query.Get());
                ++it;
                continue;
            }

            BOOL done = FALSE;
            auto hr = ctx->GetData(r.query.Get(), &done, sizeof(done),
                                   D3D11_ASYNC_GETDATA_DONOTFLUSH);
            if (hr == S_FALSE) { ++it; continue; }

            // Done (or the device is lost): release it.
            it = _retired.erase(it);
        }
    }

    // Blocks until the GPU has finished every command submitted so far.
    static void WaitForGpuIdleD3D11()
    {
        auto device = _system->getD3D11Device();
        auto ctx = _system->getD3D11Context();
        D3D11_QUERY_DESC desc = { D3D11_QUERY_EVENT, 0 };
        WRL::ComPtr<ID3D11Query> query;
        if (FAILED(device->CreateQuery(&desc, &query))) return;
        ctx->End(query.Get());
        ctx->Flush();
        BOOL done = FALSE;
        auto t0 = GetTickCount64();
        while (ctx->GetData(query.Get(), &done, sizeof(done), 0) == S_FALSE
               && GetTickCount64() - t0 < 2000) Sleep(0);
    }
};

} // namespace KlakSpout
