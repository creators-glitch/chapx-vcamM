// CHAPXCREATOR Windows 11 virtual camera host.
// Creates the "CHAPXCREATOR Camera" (Media Foundation virtual camera) and keeps it alive
// until stdin is closed (the app exits), then removes it.
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfvirtualcamera.h>
#include <cstdio>

static const wchar_t* CLSID_STR = L"{F91C8A9F-0581-4ACE-96C9-8FDACBFB491D}";

int wmain()
{
	HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr)) { printf("ERROR coinit 0x%08X\n", (unsigned)hr); return 2; }
	hr = MFStartup(MF_VERSION);
	if (FAILED(hr)) { printf("ERROR mfstartup 0x%08X\n", (unsigned)hr); return 3; }

	IMFVirtualCamera* cam = nullptr;
	hr = MFCreateVirtualCamera(MFVirtualCameraType_SoftwareCameraSource,
		MFVirtualCameraLifetime_Session, MFVirtualCameraAccess_CurrentUser,
		L"CHAPXCREATOR Camera", CLSID_STR, nullptr, 0, &cam);
	if (FAILED(hr)) { printf("ERROR create 0x%08X\n", (unsigned)hr); fflush(stdout); return 4; }

	hr = cam->Start(nullptr);
	if (FAILED(hr)) { printf("ERROR start 0x%08X\n", (unsigned)hr); fflush(stdout); cam->Release(); return 5; }

	printf("READY\n");
	fflush(stdout);

	// wait until the parent closes our stdin
	HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
	char buf[64];
	DWORD n;
	while (ReadFile(in, buf, sizeof(buf), &n, nullptr) && n > 0) {}

	cam->Remove();
	cam->Release();
	MFShutdown();
	CoUninitialize();
	return 0;
}
