#pragma once

#include "Module.h"
#include "DebugDrawPass.h"
#include "ModuleSamplers.h"

class Exercise4 : public Module {
public:
	bool init() override;
	void render() override;

private:
	ComPtr<ID3D12Resource>			vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW		vertexBufferView;
	ComPtr<ID3D12RootSignature>		rootSignature;
	ComPtr<ID3D12PipelineState>		pso;

	std::unique_ptr<DebugDrawPass>  debugDrawPass;

	Matrix mvp;
	Matrix model;
	Matrix view;
	Matrix proj;

	bool createVertexBuffer();
	bool createPSO();
	bool createRootSignatureConstant();
	void createMatrix();
};