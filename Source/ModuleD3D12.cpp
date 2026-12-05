#include "Globals.h"
#include "ModuleD3D12.h"
#include "dxgi1_2.h"
#include <iostream>
#include <Application.h>
#include <ImGuiPass.h>

ModuleD3D12::ModuleD3D12(HWND wnd) : hWnd(wnd) { }
ModuleD3D12::~ModuleD3D12() { }

bool ModuleD3D12::init() {

// Debug Layer
#if defined(_DEBUG)
	enableDebugLayer();
#endif

	getWindowSize(windowWidth, windowHeight);

	bool ok = createFactory();
	ok = ok && createDevice();

#if defined(_DEBUG)
	ok = ok && setupInfoQueue();
#endif

	ok = ok && createDrawCommandQueue();
	ok = ok && createSwapChain();
	ok = ok && createRenderTargetView();
	ok = ok && createCommandAllocator();
	ok = ok && createDrawFence();
	ok = ok && createDepthStencil();

	if (ok)
	{
		currentBackBufferIdx = swapChain->GetCurrentBackBufferIndex();
	}

	if (ok)
		imguiPass = new ImGuiPass(device.Get(), hWnd, {}, {});

	return ok;
}

bool ModuleD3D12::cleanUp() {
	flush();

	if (imguiPass)
	{
		delete imguiPass;
		imguiPass = nullptr;
	}

	if (drawEvent)
	{
		CloseHandle(drawEvent);
		drawEvent = NULL;
	}

	return true;
}

/* PRE RENDER */
void ModuleD3D12::preRender() {
	currentBackBufferIdx = swapChain->GetCurrentBackBufferIndex();
	if (drawFenceValues[currentBackBufferIdx] != 0)
	{
		drawFence->SetEventOnCompletion(drawFenceValues[currentBackBufferIdx], drawEvent);
		WaitForSingleObject(drawEvent, INFINITE);

		drawFenceValues[currentBackBufferIdx];
		lastCompletedFrame = std::max(frameValues[currentBackBufferIdx], lastCompletedFrame);
	}
	imguiPass->startFrame();

	frameIndex++;
	frameValues[currentBackBufferIdx] = frameIndex;

	commandAllocators[currentBackBufferIdx]->Reset();
}

/* POST RENDER */
void ModuleD3D12::postRender() {
	UINT syncInterval = vsync ? 1 : 0;
	UINT presentFlags = (!vsync && allowTearing) ? DXGI_PRESENT_ALLOW_TEARING : 0;

	swapChain->Present(syncInterval, presentFlags);

	signalDrawQueue();
}

UINT ModuleD3D12::signalDrawQueue()
{
	drawFenceValues[currentBackBufferIdx] = ++drawFenceCounter;
	drawCommandQueue->Signal(drawFence.Get(), drawFenceValues[currentBackBufferIdx]);

	return drawFenceCounter;
}

/* Wait until GPU is done */
void ModuleD3D12::flush() {
	if (!drawCommandQueue || !drawFence || !drawEvent)
		return;

	const UINT64 fenceValue = ++drawFenceCounter;
	HRESULT hr = drawCommandQueue->Signal(drawFence.Get(), fenceValue);
	if (FAILED(hr))
	{
		OutputDebugStringW(L"Failed to signal the D3D12 queue during shutdown.\n");
		return;
	}

	hr = drawFence->SetEventOnCompletion(fenceValue, drawEvent);
	if (FAILED(hr))
	{
		OutputDebugStringW(L"Failed to wait for the D3D12 queue during shutdown.\n");
		return;
	}

	if (WaitForSingleObject(drawEvent, INFINITE) != WAIT_OBJECT_0)
		OutputDebugStringW(L"Waiting for the D3D12 queue failed.\n");
}

bool ModuleD3D12::resizeBuffers()
{
	unsigned width = 0;
	unsigned height = 0;
	getWindowSize(width, height);

	if (width == 0 || height == 0 || (width == windowWidth && height == windowHeight))
		return true;

	flush();

	for (ComPtr<ID3D12Resource>& backBuffer : backBuffers)
		backBuffer.Reset();
	depthStencilBuffer.Reset();

	if (FAILED(swapChain->ResizeBuffers(FRAMES_IN_FLIGHT, width, height, DXGI_FORMAT_R8G8B8A8_UNORM, 0)))
		return false;

	windowWidth = width;
	windowHeight = height;
	std::fill(std::begin(drawFenceValues), std::end(drawFenceValues), 0);
	currentBackBufferIdx = swapChain->GetCurrentBackBufferIndex();

	return createRenderTargetView() && createDepthStencil();
}

/* DEBUG LAYER */
void ModuleD3D12::enableDebugLayer() {
	ComPtr<ID3D12Debug> debugInterface;
	D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
	debugInterface->EnableDebugLayer();
}

/* FACTORY */
bool ModuleD3D12::createFactory() {
	UINT createFactoryFlags = 0;
#if defined(_DEBUG)
	createFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#endif

	return SUCCEEDED(CreateDXGIFactory2(createFactoryFlags, IID_PPV_ARGS(&factory)));
}

/* DEVICE */
bool ModuleD3D12::createDevice() {
	ComPtr<IDXGIAdapter4> adapter;

	factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));
	return SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)));
}

/* INFO QUEUE */
bool ModuleD3D12::setupInfoQueue() {
	ComPtr<ID3D12InfoQueue> infoQueue;
	bool ok = SUCCEEDED(device.As(&infoQueue));
	if (ok) {
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
	}

	return ok;
}

/* COMMAND QUEUE*/
bool ModuleD3D12::createDrawCommandQueue() {
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	queueDesc.NodeMask = 0;

	return SUCCEEDED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&drawCommandQueue)));
}

/* SWAP CHAIN */
bool ModuleD3D12::createSwapChain() {
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = windowWidth;
	swapChainDesc.Height = windowHeight;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.Stereo = FALSE;
	swapChainDesc.SampleDesc = { 1, 0 };
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	ComPtr<IDXGISwapChain1> swapChain1;
	bool ok = SUCCEEDED(factory->CreateSwapChainForHwnd(drawCommandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1));

	ok = ok && SUCCEEDED(swapChain1.As(&swapChain));

	// Disable the Alt+Enter fullscreen toggle feature. Switching to fullscreen
	// will be handled manually.
	ok = SUCCEEDED(factory->MakeWindowAssociation(hWnd, DXGI_MWA_NO_ALT_ENTER));

	return ok;
}

/* RTV */
bool ModuleD3D12::createRenderTargetView() {
	bool ok = true;
	if (!rtDescriptorHeap)
	{
		D3D12_DESCRIPTOR_HEAP_DESC descriptorDesc = {};
		descriptorDesc.NumDescriptors = FRAMES_IN_FLIGHT;
		descriptorDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		descriptorDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		ok = SUCCEEDED(device->CreateDescriptorHeap(&descriptorDesc, IID_PPV_ARGS(&rtDescriptorHeap)));
	}

	if (ok) {
		UINT rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtDescriptorHeap->GetCPUDescriptorHandleForHeapStart());

		for (int i = 0; ok && i < FRAMES_IN_FLIGHT; i++) {

			ok = SUCCEEDED(swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i])));

			if (ok) {
				backBuffers[i]->SetName(L"BackBuffer");
				device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
			}

			rtvHandle.ptr += rtvDescriptorSize;
		}
	}	
	
	return ok;
}

bool ModuleD3D12::createCommandAllocator() {
	bool ok = true;

	for (int i = 0; ok && i < FRAMES_IN_FLIGHT; i++) {
		ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i])));
	}

	// Instancia la lista de comandos y la cierra de inmediato para dejarla en un estado inactivo que permita llamar a Reset() de forma segura en el primer frame.
	// CreateCommandList -> Uso inmediato, crea lista en estado abierto (recording)
	// Por qué no usar CreateCommandList1
	ok = ok && SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&commandList)));
	ok = ok && SUCCEEDED(commandList->Close());

	return ok;
}

/* Fence: synchronization object with a monotonically increasing value. The events waits for the fence to reach certain value */
bool ModuleD3D12::createDrawFence() {
	bool ok = SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&drawFence)));
	
	if (ok)
	{
		drawEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
		ok = drawEvent != NULL;
	}
	
	return ok;
}

void ModuleD3D12::getWindowSize(unsigned& width, unsigned& height)
{
	RECT clientRect = {};
	GetClientRect(hWnd, &clientRect);

	width = unsigned(clientRect.right - clientRect.left);
	height = unsigned(clientRect.bottom - clientRect.top);
}

/* Descriptor (Resource View): lightweight object that describes how to use a resource/buffer. Render Target is one of its types */
D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getRenderTargetDescriptor()
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtDescriptorHeap->GetCPUDescriptorHandleForHeapStart(), currentBackBufferIdx, device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getDepthStencilDescriptor()
{
	return dsDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
}


/*------------- EXERCISE 3 -------------*/

bool ModuleD3D12::createDepthStencil() {
	CD3DX12_HEAP_PROPERTIES heapProperties = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, windowWidth, windowHeight, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);	// arraySize = 1, mipLevels = 1 (0 would allocate a full mip chain)

	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;
	bool ok = SUCCEEDED(device->CreateCommittedResource(&heapProperties, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer)));

	if (ok)
	{
		depthStencilBuffer->SetName(L"Depth/Stencil Texture");

		if (!dsDescriptorHeap)
		{
			D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
			dsvHeapDesc.NumDescriptors = 1;
			dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
			dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
			ok = SUCCEEDED(device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsDescriptorHeap)));

			if (ok) dsDescriptorHeap->SetName(L"Depth/Stencil Resource Heap");
		}
	}

	if (ok)
	{
		device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, dsDescriptorHeap->GetCPUDescriptorHandleForHeapStart());
	}

	return ok;
}