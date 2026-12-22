#pragma once
#include <vector>
// Reads BGRA frames pushed by the CHAPXCREATOR app over a named pipe.
// Pipe: \\.\pipe\chapxcreator-vcam  (server = app, client = this DLL, inside Windows Frame Server)
// Per frame: DWORD 'CXFR'(0x52465843), DWORD width, DWORD height, then width*height*4 bytes BGRA, top-down.
class FrameReceiver
{
public:
	static FrameReceiver& Instance();
	void AddRef();
	void Release();
	// copies newest frame if it matches w x h and is fresh (<1.5 s). returns false otherwise
	bool CopyLatest(UINT w, UINT h, BYTE* dst, size_t dstSize);

private:
	FrameReceiver() = default;
	static DWORD WINAPI ThreadProc(LPVOID p);
	void Run();

	CRITICAL_SECTION _cs{};
	bool _csInit = false;
	LONG _refs = 0;
	HANDLE _thread = nullptr;
	volatile LONG _stop = 0;
	std::vector<BYTE> _frame;
	UINT _w = 0, _h = 0;
	ULONGLONG _tick = 0;
};
