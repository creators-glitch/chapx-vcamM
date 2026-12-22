#pragma once
#include <vector>

// CPU-only generator: shows the newest frame sent by the CHAPXCREATOR app, or a standby image.
class FrameGenerator
{
	UINT _width = 0;
	UINT _height = 0;
	ULONGLONG _frame = 0;
	std::vector<BYTE> _bgra;    // latest frame (BGRA top-down)
	std::vector<BYTE> _standby; // navy standby image
	bool _receiverOn = false;

public:
	FrameGenerator() {}
	~FrameGenerator();

	HRESULT SetD3DManager(IUnknown* manager, UINT width, UINT height);
	const bool HasD3DManager() const;
	HRESULT EnsureRenderTarget(UINT width, UINT height);
	HRESULT Generate(IMFSample* sample, REFGUID format, IMFSample** outSample);
};
