#include "pch.h"
#include "FrameReceiver.h"

#define CX_PIPE L"\\\\.\\pipe\\chapxcreator-vcam"
#define CX_MAGIC 0x52465843u

FrameReceiver& FrameReceiver::Instance()
{
	static FrameReceiver inst;
	return inst;
}

void FrameReceiver::AddRef()
{
	if (!_csInit) { InitializeCriticalSection(&_cs); _csInit = true; }
	if (InterlockedIncrement(&_refs) == 1)
	{
		_stop = 0;
		_thread = CreateThread(nullptr, 0, ThreadProc, this, 0, nullptr);
	}
}

void FrameReceiver::Release()
{
	if (InterlockedDecrement(&_refs) == 0 && _thread)
	{
		InterlockedExchange(&_stop, 1);
		WaitForSingleObject(_thread, 2000);
		CloseHandle(_thread);
		_thread = nullptr;
	}
}

bool FrameReceiver::CopyLatest(UINT w, UINT h, BYTE* dst, size_t dstSize)
{
	if (!_csInit) return false;
	bool ok = false;
	EnterCriticalSection(&_cs);
	size_t need = (size_t)w * h * 4;
	if (_w == w && _h == h && _frame.size() == need && dstSize >= need && GetTickCount64() - _tick < 1500)
	{
		memcpy(dst, _frame.data(), need);
		ok = true;
	}
	LeaveCriticalSection(&_cs);
	return ok;
}

DWORD WINAPI FrameReceiver::ThreadProc(LPVOID p)
{
	((FrameReceiver*)p)->Run();
	return 0;
}

static bool ReadExact(HANDLE h, BYTE* buf, DWORD len, volatile LONG* stop)
{
	DWORD got = 0;
	while (got < len)
	{
		if (*stop) return false;
		DWORD avail = 0;
		if (!PeekNamedPipe(h, nullptr, 0, nullptr, &avail, nullptr)) return false; // broken pipe
		if (avail == 0) { Sleep(4); continue; }
		DWORD n = 0;
		if (!ReadFile(h, buf + got, min(avail, len - got), &n, nullptr) || n == 0) return false;
		got += n;
	}
	return true;
}

void FrameReceiver::Run()
{
	std::vector<BYTE> tmp;
	while (!_stop)
	{
		HANDLE h = CreateFileW(CX_PIPE, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
		if (h == INVALID_HANDLE_VALUE) { Sleep(300); continue; }

		while (!_stop)
		{
			DWORD hdr[3];
			if (!ReadExact(h, (BYTE*)hdr, sizeof(hdr), &_stop)) break;
			if (hdr[0] != CX_MAGIC || hdr[1] == 0 || hdr[2] == 0 || hdr[1] > 4096 || hdr[2] > 4096) break; // desync -> reconnect
			size_t size = (size_t)hdr[1] * hdr[2] * 4;
			tmp.resize(size);
			if (!ReadExact(h, tmp.data(), (DWORD)size, &_stop)) break;

			EnterCriticalSection(&_cs);
			_frame.swap(tmp);
			_w = hdr[1]; _h = hdr[2];
			_tick = GetTickCount64();
			LeaveCriticalSection(&_cs);
		}
		CloseHandle(h);
	}
}
