// GLib.h : NovaLogic's graphics library ("GLib", the "GHW" log), as much of
// it as TrnGen.exe links: the log and the list of textures (the retail code
// at 0x40a370..0x40a830). The renderer itself is not in TrnGen.exe.
//

#if !defined(AFX_GLIB_H__TRNGEN__INCLUDED_)
#define AFX_GLIB_H__TRNGEN__INCLUDED_

#include <windows.h>
#include <stdio.h>

// A vector with an empty constructor, as Direct3D's D3DVECTOR has with
// D3D_OVERLOADS: the file's globals of it give the empty static
// initialisers at 0x40a370..0x40a400.
struct GVECTOR
{
	GVECTOR() {}
	float x, y, z;
};

// What the hardware device reports: the log writes its GUID.
struct GDEVICEINFO
{
	BYTE m_Unknown000[0x958];
	GUID m_guidDevice;			// +0x958
};

class CGTexture
{
public:
	~CGTexture();

	CGTexture *m_pNext;			// +0
	BYTE m_Unknown04[0x50];
	int m_nWidth;				// +0x54
	int m_nHeight;				// +0x58
	BYTE m_Unknown5c[0x30];
	IUnknown *m_pSurface;		// +0x8c
	IUnknown *m_pTexture;		// +0x90
	HBITMAP m_hBitmap;			// +0x94
	void *m_pBits;				// +0x98

	static CGTexture *s_pList;
	static int s_nBytes;
};

class CGLib
{
public:
	CGLib();
	void Log(const char *text);

	int m_Unknown0000[8];		// +0..+0x1c
	BYTE m_Unknown0020[0xc];
	int m_nUnknown002c;			// +0x2c
	BYTE m_Unknown0030[0x8de0];
	int m_Unknown8e10[10];		// +0x8e10
	BYTE m_Unknown8e38[0x18];
	int m_Unknown8e50[8];		// +0x8e50..+0x8e6c
	BYTE m_Unknown8e70[0x10];
	int m_nUnknown8e80;			// +0x8e80
	GDEVICEINFO *m_pDevice;		// +0x8e84
	int m_nUnknown8e88;
	int m_Unknown8e8c[5];		// +0x8e8c..+0x8e9c
	BYTE m_Unknown8ea0[0x7c];
	int m_nUnknown8f1c;			// +0x8f1c
	int m_nUnknown8f20;			// +0x8f20
};

extern CGLib g_GLib;

#endif // !defined(AFX_GLIB_H__TRNGEN__INCLUDED_)
