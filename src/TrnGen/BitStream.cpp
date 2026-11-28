// BitStream.cpp : a growable buffer written in fields of a few bits
//

#include "stdafx.h"
#include "BitStream.h"

CBitStream::CBitStream(int size)
{
	memset(this, 0, sizeof(CBitStream));
	if (size)
	{
		m_pData = (char *)malloc(size);
		m_nSize = size;
		m_bOwner = 1;
		*m_pData = 0;
	}
}

CBitStream::~CBitStream()
{
}

void CBitStream::Resize(int size)
{
	if (m_pData == NULL)
	{
		m_pData = (char *)malloc(size);
		m_nSize = size;
	}
	else if (m_bOwner)
	{
		m_pData = (char *)realloc(m_pData, size);
		m_nSize = size;
	}
}

void CBitStream::SetBits(int bits)
{
	m_nBits = bits;
	m_nMask = (1 << bits) - 1;
}

void CBitStream::Seek(int pos, int bit)
{
	if (bit > 8)
	{
		m_nPos = pos + (bit >> 3);
		m_nBit = bit & 7;
	}
	else
	{
		m_nBit = bit;
		m_nPos = pos;
	}
}

void CBitStream::AlignByte()
{
	if (m_nBit)
	{
		m_nBit = 0;
		m_nPos++;
	}
}

void CBitStream::AlignDword()
{
	if (m_nBit || (m_nPos & 3))
	{
		if (m_nBit)
			m_nPos++;
		m_nBit = 0;
		m_nPos = (m_nPos + 3) & ~3;
	}
}

void CBitStream::Save(char *filename)
{
	HFILE file = _lcreat(filename, 0);
	if (file != HFILE_ERROR)
	{
		_lwrite(file, m_pData, m_nUsed + 4);
		_lclose(file);
	}
}

void CBitStream::Write(void *data, int size)
{
	if (m_pData == NULL)
		Resize(0x4000);
	if (m_nPos + size >= m_nSize)
		Resize(m_nSize + 0x4000);
	if (m_nBit)
	{
		m_nBit = 0;
		m_nPos++;
	}
	memcpy(m_pData + m_nPos, data, size);
	m_nPos += size;
}

void CBitStream::Write(int bits, unsigned int value)
{
	SetBits(bits);
	Put(value);
}

void CBitStream::Put(unsigned int value)
{
	unsigned int *p;

	if (m_pData == NULL)
		Resize(0x4000);
	if (((m_nBit + 31 + m_nBits) >> 3) + 32 + m_nPos >= m_nSize)
		Resize(m_nSize + 0x4000);
	p = (unsigned int *)(m_pData + m_nPos);
	*p = (*p & ~(m_nMask << m_nBit)) | ((value & m_nMask) << m_nBit);
	m_nPos += (m_nBits + m_nBit) >> 3;
	m_nBit = (m_nBits + m_nBit) & 7;
	if (m_nPos + 1 > m_nUsed)
		m_nUsed = m_nPos + 1;
}
