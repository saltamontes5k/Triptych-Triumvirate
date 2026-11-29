#include <dinput.h>
#include "IDirectInputDevice8Hook.h"
#include "nms_window.h"

static bool mSpaceKeyState = false;
static bool mLastSpaceKeyState = false;

// TODO Add your own known gamepad GUIDs here!

IDirectInputDevice8Hook::IDirectInputDevice8Hook(IDirectInput8 * dinput, IDirectInputDevice8 * dinputdevice, REFGUID guid)
{
	m_pDI = dinput;
	m_pDIDevice = dinputdevice;
	m_GUID = guid;
}

/*** IUnknown methods ***/
HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::QueryInterface(REFIID riid, LPVOID * ppvObj)
{
	return m_pDIDevice->QueryInterface(riid, ppvObj);
}

ULONG STDMETHODCALLTYPE IDirectInputDevice8Hook::AddRef()
{
	return m_pDIDevice->AddRef();
}

ULONG STDMETHODCALLTYPE IDirectInputDevice8Hook::Release()
{
	ULONG uRet = m_pDIDevice->Release();

	if (uRet == 0)
		// If the reference count is 0 delete ourselves
		delete this;

	return uRet;
}

/*** IDirectInputDevice8A methods ***/
HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetCapabilities(LPDIDEVCAPS p0)
{
	return m_pDIDevice->GetCapabilities(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA p0, LPVOID p1, DWORD p2)
{
	return m_pDIDevice->EnumObjects(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetProperty(REFGUID rguid, LPDIPROPHEADER p1)
{
	return m_pDIDevice->GetProperty(rguid, p1);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SetProperty(REFGUID rguid, LPCDIPROPHEADER p1)
{
	return m_pDIDevice->SetProperty(rguid, p1);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::Acquire()
{
	return m_pDIDevice->Acquire();
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::Unacquire()
{
	return m_pDIDevice->Unacquire();
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetDeviceState(DWORD p0, LPVOID p1)
{
	// Forward call
	HRESULT hResult = m_pDIDevice->GetDeviceState(p0, p1);

	// NMS script windows: the game polls the keyboard here (immediate mode) as
	// well as through GetDeviceData, and some states only ever show up here --
	// which is why Snake never saw an arrow key. Watch the 256-byte keyboard
	// state for new presses, feed them to the capture window, and blank the
	// ones it consumes so the character does not also move.
	if (SUCCEEDED(hResult) && p1 && p0 == 256 && m_isKeyboard &&
		NMSWin::Manager::Get().KeyCaptureActive()) {
		static uint8_t s_prev[256] = {0};
		uint8_t* state = static_cast<uint8_t*>(p1);
		for (int i = 0; i < 256; i++) {
			const bool down = (state[i] & 0x80) != 0;
			if (down && !s_prev[i]) {
				if (NMSWin::Manager::Get().FeedKey(static_cast<uint32_t>(i), true)) {
					state[i] = 0; // consumed: keep it away from the game
				}
			}
			s_prev[i] = down;
		}
	}
	return hResult;
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetDeviceData(DWORD p0, LPDIDEVICEOBJECTDATA p1, LPDWORD p2, DWORD p3)
{
	// Forward call
	HRESULT hResult = m_pDIDevice->GetDeviceData(p0, p1, p2, p3);

	// NMS script windows: while a key-capture window is open, feed the
	// keyboard entries to it and drop the ones it consumes so the game never
	// sees them (arrows/letters go to Snake, typing goes to input boxes, ...)
	// KEYBOARD DEVICE ONLY: mouse DIMOFS offsets (X=0, Y=4, Z=8) overlap the
	// low keyboard scan codes, so filtering the mouse device here used to eat
	// the mouse's Y-axis data as fake digit keypresses -- cursor hit-testing
	// broke and every click landed nowhere while a capture window was open.
	if (SUCCEEDED(hResult) && p1 && p2 && *p2 > 0 && NMSWin::Manager::Get().KeyCaptureActive()) {
		if (!m_isKeyboard) {
			return hResult;
		}

		DWORD kept = 0;
		for (DWORD i = 0; i < *p2; i++) {
			bool down = (p1[i].dwData & 0x80) != 0;
			if (NMSWin::Manager::Get().FeedKey(p1[i].dwOfs, down)) {
				continue; // consumed: do not forward to the game
			}
			p1[kept++] = p1[i];
		}
		*p2 = kept;
	}

	// Return result
	return hResult;
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SetDataFormat(LPCDIDATAFORMAT p0)
{
	// The keyboard's data format is the 256-byte DIK array. Using this instead of
	// a GUID compare keeps the capture/suppression working when the game creates
	// its keyboard device through a GUID alias (GUID_SysKeyboardEm and friends),
	// which is why the character kept walking while Snake was open.
	if (p0) {
		m_isKeyboard = (p0->dwDataSize == 256);
	}
	return m_pDIDevice->SetDataFormat(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SetEventNotification(HANDLE p0)
{
	return m_pDIDevice->SetEventNotification(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SetCooperativeLevel(HWND p0, DWORD p1)
{
	return m_pDIDevice->SetCooperativeLevel(p0, p1);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetObjectInfo(LPDIDEVICEOBJECTINSTANCE p0, DWORD p1, DWORD p2)
{
	return m_pDIDevice->GetObjectInfo(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetDeviceInfo(LPDIDEVICEINSTANCE p0)
{
	return m_pDIDevice->GetDeviceInfo(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::RunControlPanel(HWND p0, DWORD p1)
{
	return m_pDIDevice->RunControlPanel(p0, p1);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::Initialize(HINSTANCE p0, DWORD p1, REFGUID rguid)
{
	return m_pDIDevice->Initialize(p0, p1, rguid);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::CreateEffect(REFGUID rguid, LPCDIEFFECT p1, LPDIRECTINPUTEFFECT * p2, LPUNKNOWN p3)
{
	return m_pDIDevice->CreateEffect(rguid, p1, p2, p3);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::EnumEffects(LPDIENUMEFFECTSCALLBACK p0, LPVOID p1, DWORD p2)
{
	return m_pDIDevice->EnumEffects(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetEffectInfo(LPDIEFFECTINFO p0, REFGUID rguid)
{
	return m_pDIDevice->GetEffectInfo(p0, rguid);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetForceFeedbackState(LPDWORD p0)
{
	return m_pDIDevice->GetForceFeedbackState(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SendForceFeedbackCommand(DWORD p0)
{
	return m_pDIDevice->SendForceFeedbackCommand(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK p0, LPVOID p1, DWORD p2)
{
	return m_pDIDevice->EnumCreatedEffectObjects(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::Escape(LPDIEFFESCAPE p0)
{
	return m_pDIDevice->Escape(p0);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::Poll()
{
	return m_pDIDevice->Poll();
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SendDeviceData(DWORD p0, LPCDIDEVICEOBJECTDATA p1, LPDWORD p2, DWORD p3)
{
	return m_pDIDevice->SendDeviceData(p0, p1, p2, p3);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::EnumEffectsInFile(LPCSTR p0, LPDIENUMEFFECTSINFILECALLBACK p1, LPVOID p2, DWORD p3)
{
	return m_pDIDevice->EnumEffectsInFile(p0, p1, p2, p3);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::WriteEffectToFile(LPCSTR p0, DWORD p2, LPDIFILEEFFECT p3, DWORD p4)
{
	return m_pDIDevice->WriteEffectToFile(p0, p2, p3, p4);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::BuildActionMap(LPDIACTIONFORMAT p0, LPCSTR p1, DWORD p2)
{
	return m_pDIDevice->BuildActionMap(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::SetActionMap(LPDIACTIONFORMAT p0, LPCSTR p1, DWORD p2)
{
	return m_pDIDevice->SetActionMap(p0, p1, p2);
}

HRESULT STDMETHODCALLTYPE IDirectInputDevice8Hook::GetImageInfo(LPDIDEVICEIMAGEINFOHEADER p0)
{
	return m_pDIDevice->GetImageInfo(p0);
}
