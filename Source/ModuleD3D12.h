#pragma once

#include "Module.h"
#include "dxgi1_6.h"
class ImGuiPass;

class ModuleD3D12 : public Module {

private:
	HWND								hWnd = NULL;
	ComPtr<IDXGIFactory6>				factory;
	// ComPtr<IDXGIAdapter4>			adapter;
	ComPtr<ID3D12Device5>				device;

	ComPtr<IDXGISwapChain4>				swapChain;
	ComPtr<ID3D12DescriptorHeap>        rtDescriptorHeap;
	ComPtr<ID3D12Resource>              backBuffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12DescriptorHeap>        dsDescriptorHeap;
	ComPtr<ID3D12Resource>				depthStencilBuffer;

	ComPtr<ID3D12GraphicsCommandList4>  commandList;
	ComPtr<ID3D12CommandAllocator>		commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12CommandQueue>			drawCommandQueue;

	ComPtr<ID3D12Fence1>				drawFence;
	HANDLE								drawEvent = NULL;
	unsigned                            drawFenceCounter = 0;
	unsigned                            drawFenceValues[FRAMES_IN_FLIGHT] = { 0, 0, 0 };

	unsigned                            frameValues[FRAMES_IN_FLIGHT] = { 0, 0, 0 };
	unsigned                            frameIndex = 0;
	unsigned                            lastCompletedFrame = 0;

	bool                                allowTearing = false;
	bool                                vsync = false;
	unsigned                            currentBackBufferIdx = 0;

	unsigned                            windowWidth = 0;
	unsigned                            windowHeight = 0;

	ImGuiPass*							imguiPass = nullptr;

public:
	ModuleD3D12(HWND hWnd);
	~ModuleD3D12();

	bool								init() override;
	bool								cleanUp() override;

	void                                preRender() override;
	void                                postRender() override;

	void								flush();
	bool								resizeBuffers();

	HWND								getHwnd() { return hWnd; }
	ID3D12Device5*						getDevice() { return device.Get(); }
	ID3D12GraphicsCommandList*			getCommandList() { return commandList.Get(); }
	ID3D12CommandAllocator*				getCommandAllocator() { return commandAllocators[currentBackBufferIdx].Get(); }
	ID3D12Resource*						getBackBuffer() { return backBuffers[currentBackBufferIdx].Get(); }
	ImGuiPass*							getImGuiPass() { return imguiPass; }
	ID3D12CommandQueue*					getDrawCommandQueue() { return drawCommandQueue.Get(); }

	D3D12_CPU_DESCRIPTOR_HANDLE         getRenderTargetDescriptor();
	D3D12_CPU_DESCRIPTOR_HANDLE			getDepthStencilDescriptor();

	UINT								signalDrawQueue();

	unsigned                            getCurrentFrame() const { return frameIndex; }
	unsigned                            getLastCompletedFrame() const { return lastCompletedFrame; }

	unsigned                            getWindowWidth() const { return windowWidth; }
	unsigned                            getWindowHeight() const { return windowHeight; }

	ComPtr<ID3D12GraphicsCommandList>	createCommandList();

private:
	void getWindowSize(unsigned& width, unsigned& height);

	void enableDebugLayer();
	bool createFactory();
	bool createDevice();
	bool setupInfoQueue();
	bool createSwapChain();
	bool createRenderTargetView();
	bool createDrawCommandQueue();
	bool createCommandAllocator();
	bool createDrawFence();
	bool createDepthStencil();
};