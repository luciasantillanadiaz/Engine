#include "Globals.h"
#include "ModuleResources.h"
#include <ModuleD3D12.h>
#include <Application.h>

ModuleResources::ModuleResources() {}
ModuleResources::~ModuleResources() {}

bool ModuleResources::init() {
    ModuleD3D12* d3d12 = app->getD3D12();
    ID3D12Device4* device = d3d12->getDevice();

    bool ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)));
    ok = ok && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
    ok = ok && SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

    return ok;
}

bool ModuleResources::cleanUp() { return true; }

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(size_t size, const char* name)
{
    ID3D12Device2* device = app->getD3D12()->getDevice();

    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));

    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name) {
    ComPtr<ID3D12Resource> buffer = createUploadBuffer(size, name);

    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));

    memcpy(pData, data, size);

    buffer->Unmap(0, nullptr);

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name)
{
    ID3D12Device2* device = app->getD3D12()->getDevice();

    ComPtr<ID3D12Resource> buffer;

    CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
    CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size, flags);
    device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));

    if (name)
    {
        std::wstring convertStr(name, name + strlen(name));
        buffer->SetName(convertStr.c_str());
    }

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const char* name) {
    ComPtr<ID3D12Resource> vertexBuffer = createDefaultBuffer(size, D3D12_RESOURCE_FLAG_NONE, name);
    ComPtr<ID3D12Resource> stagingBuffer = createUploadBuffer(size, nullptr);

    // Fill staging buffer
    BYTE* pData = nullptr;
    CD3DX12_RANGE readRange(0, 0);
    stagingBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
    memcpy(pData, data, size);
    stagingBuffer->Unmap(0, nullptr);

    // Copy data
    ModuleD3D12* d3d12 = app->getD3D12();
    commandList->CopyResource(vertexBuffer.Get(), stagingBuffer.Get());

    /*
    * Se prefiere el uso de CopyBufferRegion porque es menos restrictivo entre otras cosas,
    * pero en este caso los dos miden lo mismo y el resultado es el mismo.
    * commandList->CopyBufferRegion(buffer.Get(), 0, upload.Get(), 0, size);
    */

    // Execute commandList
    commandList->Close();
    ID3D12CommandList* commandLists[] = { commandList.Get() };
    d3d12->getDrawCommandQueue()->ExecuteCommandLists(1, commandLists);

    // Clean command list
    d3d12->flush();

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);

    return vertexBuffer;
}