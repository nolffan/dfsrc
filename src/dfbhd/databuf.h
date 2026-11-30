// databuf.h -- a buffer of data that grows (databuf.cpp, package P3).

#ifndef DATABUF_H
#define DATABUF_H

// A buffer of data (0x34 bytes). The data has a zero byte after its end.
class CDataBuf {
public:
    char *data;                                 // +0x00
    int size;                                   // +0x04, the size of the block
    int len;                                    // +0x08, the length of the data
    int pos;                                    // +0x0c, the position of the next write
    int grow;                                   // +0x10
    char name[0x20];                            // +0x14

    CDataBuf();                                                  // 0x4467e0
    ~CDataBuf() { Free(); }
    void Free(void);                                             // 0x446850
    void Init(int grow, char *name);                             // 0x446870
    char *Data(void);                                            // 0x446910
    int Length(void);                                            // 0x446920
    void Truncate(int n);                                        // 0x446930
    int Seek(int whence, int offset);                            // 0x446960
    int SetSize(int n);                                          // 0x4469b0
    int Write(void *src, int n);                                 // 0x446ad0
    int WriteChar(char c);                                       // 0x446b70
    int WriteShort(short s);                                     // 0x446b90
    int WriteInt(int i);                                         // 0x446bb0
    int WriteText(char *text);                                   // 0x446bd0
};

#endif
