#include "pch.h"
#include "Undocumented.h"
#include "Tools.h"
#include "EnumNames.h"
#include "MFTools.h"
#include "FrameReceiver.h"
#include "FrameGenerator.h"

FrameGenerator::~FrameGenerator()
{
	if (_receiverOn) FrameReceiver::Instance().Release();
}

const bool FrameGenerator::HasD3DManager() const { return false; }

HRESULT FrameGenerator::SetD3DManager(IUnknown*, UINT, UINT) { return S_OK; }

HRESULT FrameGenerator::EnsureRenderTarget(UINT width, UINT height)
{
	_width = width;
	_height = height;
	_bgra.assign((size_t)width * height * 4, 0);

	// standby image: dark navy with a blue gradient band, shown until the app sends frames
	_standby.assign((size_t)width * height * 4, 0);
	for (UINT y = 0; y < height; y++)
	{
		BYTE* row = _standby.data() + (size_t)y * width * 4;
		float t = (float)y / height;
		BYTE b = (BYTE)(40 + 90 * t), g = (BYTE)(14 + 30 * t), r = (BYTE)(6 + 10 * t);
		for (UINT x = 0; x < width; x++)
		{
			row[x * 4 + 0] = b; row[x * 4 + 1] = g; row[x * 4 + 2] = r; row[x * 4 + 3] = 255;
		}
	}
	if (!_receiverOn) { FrameReceiver::Instance().AddRef(); _receiverOn = true; }
	return S_OK;
}

HRESULT FrameGenerator::Generate(IMFSample* sample, REFGUID format, IMFSample** outSample)
{
	RETURN_HR_IF_NULL(E_POINTER, sample);
	RETURN_HR_IF_NULL(E_POINTER, outSample);
	*outSample = nullptr;
	RETURN_HR_IF(E_UNEXPECTED, _bgra.empty());

	const BYTE* src = _standby.data();
	if (FrameReceiver::Instance().CopyLatest(_width, _height, _bgra.data(), _bgra.size()))
		src = _bgra.data();

	wil::com_ptr_nothrow<IMFMediaBuffer> mediaBuffer;
	RETURN_IF_FAILED(sample->GetBufferByIndex(0, &mediaBuffer));
	wil::com_ptr_nothrow<IMF2DBuffer2> buffer2D;
	BYTE* scanline;
	LONG pitch;
	BYTE* start;
	DWORD length;
	RETURN_IF_FAILED(mediaBuffer->QueryInterface(IID_PPV_ARGS(&buffer2D)));
	RETURN_IF_FAILED(buffer2D->Lock2DSize(MF2DBuffer_LockFlags_Write, &scanline, &pitch, &start, &length));

	HRESULT hr;
	const UINT stride = _width * 4;
	if (format == MFVideoFormat_NV12)
	{
		hr = RGB32ToNV12((BYTE*)src, (ULONG)(stride * _height), (LONG)stride, _width, _height, scanline, length, pitch);
	}
	else
	{
		hr = S_OK;
		LONG dstPitch = pitch < 0 ? -pitch : pitch;
		if ((UINT)dstPitch == stride && length >= stride * _height)
		{
			memcpy(scanline, src, (size_t)stride * _height);
		}
		else
		{
			for (UINT y = 0; y < _height; y++)
				memcpy(scanline + (size_t)y * pitch, src + (size_t)y * stride, stride);
		}
	}

	buffer2D->Unlock2D();
	if (SUCCEEDED(hr))
	{
		_frame++;
		sample->AddRef();
		*outSample = sample;
	}
	return hr;
}
