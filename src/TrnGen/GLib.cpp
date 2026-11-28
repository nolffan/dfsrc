// GLib.cpp : NovaLogic's graphics library, the part that TrnGen.exe links
// (the retail code at 0x40a370..0x40a830)
//

#include "GLib.h"

#define LOG_LINE "----------------------------------------------------------------\n"

GVECTOR g_vUnknown1;
GVECTOR g_vUnknown2;
GVECTOR g_vUnknown3;
GVECTOR g_vUnknown4;
GVECTOR g_vUnknown5;

CGLib g_GLib;

static BOOL s_bLogStarted;
static int s_nUnknown1;
static int s_nUnknown2;
int CGTexture::s_nBytes;

void CGLib::Log(const char *text)
{
	FILE *fp;
	SYSTEMTIME time;
	GUID *guid;

	if (!s_bLogStarted) {
		fp = fopen("ghw.txt", "wt+");
		if (fp == NULL)
			return;
		GetLocalTime(&time);
		fprintf(fp, LOG_LINE);
		fprintf(fp, "GHW.TXT - LOG FILE - %i/%i/%i, %i:%02i:%02i\n",
				time.wMonth, time.wDay, time.wYear,
				time.wHour, time.wMinute, time.wSecond);
		fprintf(fp, LOG_LINE);
		if (m_pDevice != NULL) {
			guid = &m_pDevice->m_guidDevice;
			fprintf(fp, "GUID:       %08X-%04X-%04X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
					guid->Data1, guid->Data2, guid->Data3,
					guid->Data4[0], guid->Data4[1], guid->Data4[2], guid->Data4[3],
					guid->Data4[4], guid->Data4[5], guid->Data4[6], guid->Data4[7]);
			fprintf(fp, LOG_LINE);
		}
		s_bLogStarted = TRUE;
	} else
		fp = fopen("ghw.txt", "a");
	if (fp == NULL)
		return;
	if (stricmp(text, "<GUID>") == 0) {
		if (m_pDevice != NULL) {
			guid = &m_pDevice->m_guidDevice;
			fprintf(fp, "GUID:       %08X-%04X-%04X-%02X-%02X-%02X-%02X-%02X-%02X-%02X-%02X\n",
					guid->Data1, guid->Data2, guid->Data3,
					guid->Data4[0], guid->Data4[1], guid->Data4[2], guid->Data4[3],
					guid->Data4[4], guid->Data4[5], guid->Data4[6], guid->Data4[7]);
		}
	} else if (stricmp(text, "<BREAK>") == 0)
		fprintf(fp, LOG_LINE);
	else
		fprintf(fp, text);
	fclose(fp);
}

CGLib::CGLib()
{
	m_Unknown0000[0] = 0;
	m_nUnknown8e80 = 0;
	m_Unknown8e8c[0] = 0;
	m_Unknown8e8c[1] = 0;
	m_Unknown8e8c[2] = 0;
	m_nUnknown8f1c = 0;
	m_Unknown8e8c[3] = 0;
	m_Unknown8e8c[4] = 0;
	m_Unknown0000[1] = 0;
	m_Unknown0000[2] = 0;
	m_Unknown0000[3] = 0;
	m_Unknown0000[4] = 0;
	m_Unknown0000[5] = 0;
	m_Unknown0000[6] = 0;
	m_nUnknown8f20 = 0;
	m_Unknown0000[7] = 0;
	m_nUnknown002c = 7;
	memset(m_Unknown8e10, 0, sizeof(m_Unknown8e10));
	m_Unknown8e50[0] = 0;
	m_Unknown8e50[1] = 0;
	m_Unknown8e50[2] = 0;
	m_Unknown8e50[3] = 0;
	m_Unknown8e50[4] = 0;
	m_Unknown8e50[5] = 0;
	m_Unknown8e50[6] = 0;
	m_Unknown8e50[7] = 0;
	s_nUnknown1 = 0;
	s_nUnknown2 = 0;
	Log("GLib Release Version\n");
	CGTexture::s_nBytes = 0;
}

// A byte repeated in the four bytes of a DWORD, for each byte value
DWORD g_ByteDwords[256];
CGTexture *CGTexture::s_pList;
int g_nTextureMemory;

// Fills the table, and at the exit releases every texture still in the list
static class CGLibStatics
{
public:
	CGLibStatics()
	{
		for (int i = 0; i < 256; i++)
			g_ByteDwords[i] = i * 0x01010101;
	}
	~CGLibStatics()
	{
		while (CGTexture::s_pList != NULL)
			delete CGTexture::s_pList;
	}
} s_GLibStatics;

CGTexture::~CGTexture()
{
	CGTexture *texture;

	s_nBytes -= 4;
	g_nTextureMemory -= m_nWidth * m_nHeight * 4;
	if (m_pSurface != NULL) {
		m_pSurface->Release();
		m_pSurface = NULL;
	}
	if (m_pTexture != NULL) {
		m_pTexture->Release();
		m_pTexture = NULL;
	}
	if (m_pBits != NULL)
		free(m_pBits);
	if (m_hBitmap != NULL)
		DeleteObject(m_hBitmap);
	if (s_pList == this) {
		s_pList = m_pNext;
		return;
	}
	for (texture = s_pList; texture != NULL; texture = texture->m_pNext)
		if (texture->m_pNext == this)
			texture->m_pNext = m_pNext;
}
