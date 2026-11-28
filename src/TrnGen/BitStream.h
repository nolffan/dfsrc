// BitStream.h : a growable buffer written in fields of a few bits
//

#if !defined(AFX_BITSTREAM_H__TRNGEN__INCLUDED_)
#define AFX_BITSTREAM_H__TRNGEN__INCLUDED_

class CBitStream
{
public:
	CBitStream(int size);
	~CBitStream();

	void Resize(int size);
	void SetBits(int bits);
	void Seek(int pos, int bit);
	void AlignByte();
	void AlignDword();
	void Save(char *filename);
	void Write(void *data, int size);
	void Write(int bits, unsigned int value);
	void Put(unsigned int value);

	char *m_pData;
	int m_nSize;
	int m_bOwner;
	int m_nBits;
	int m_nPos;
	int m_nBit;
	unsigned int m_nMask;
	int m_nUsed;
};

#endif // !defined(AFX_BITSTREAM_H__TRNGEN__INCLUDED_)
