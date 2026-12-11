// vshader.cpp: the vertex shader of the 3D view (the skinned models).
// dfbhdmed.exe 0x422620..0x422715. C++: 0x422620, 0x422630 and 0x422650
// are the initialisers ($E) of its globals.
#include <windows.h>
#include <string.h>
#include <d3d8.h>
#include <d3dx8core.h>
#include <d3dx8math.h>

IDirect3DDevice8 *Ghw_GetDevice();      // 0x484220 (GLib2)

extern "C" int g_4c5b5c;                // 0x4c5b5c: hardware vertex processing

// The initialisers 0x422620 and 0x422650 are only "ret": globals of a class
// with an empty constructor (the names and addresses are not known yet).
D3DXVECTOR3 g_VsUnknown1;               // (0x422620)
static const float s_VsScale = 1.0f;    // 0x4a0400
float g_567928 = 1.0f / s_VsScale;      // 0x567928 (0x422630)
D3DXVECTOR3 g_VsUnknown2;               // (0x422650)

// the declaration of the vertices of the shader
DWORD g_VsDecl[] = {                    // 0x4a96f0
	D3DVSD_STREAM(0),
	D3DVSD_REG(0, D3DVSDT_FLOAT3),
	D3DVSD_REG(1, D3DVSDT_FLOAT3),
	D3DVSD_REG(2, D3DVSDT_D3DCOLOR),
	D3DVSD_REG(3, D3DVSDT_FLOAT3),
	D3DVSD_REG(5, D3DVSDT_D3DCOLOR),
	D3DVSD_REG(7, D3DVSDT_FLOAT2),
	D3DVSD_REG(8, D3DVSDT_FLOAT2),
	D3DVSD_END()
};

char *g_VsText =                        // 0x4a9714
	"\n"
	" vs.1.1\t\t// version instruction\r\n"
	"  mul r11,\t  v2,    c25.xxxx\r\n"
	"  add r10.w, v3.x,  v3.y\r\n"
	"  add r10.z, r10.w, v3.z\r\n"
	"  sub r10.x, c25.y, r10.z\r\n"
	"  mov a0.x, r11.x\r\n"
	"  dp4 r0.x, v0, c[ a0.x + 32 ]\r\n"
	"  dp4 r0.y, v0, c[ a0.x + 33 ]\r\n"
	"  dp4 r0.z, v0, c[ a0.x + 34 ]\r\n"
	"  dp4 r0.w, v0, c[ a0.x + 35 ]\r\n"
	"  mov a0.x, r11.y\r\n"
	"  dp4 r1.x, v0, c[ a0.x + 32 ]\r\n"
	"  dp4 r1.y, v0, c[ a0.x + 33 ]\r\n"
	"  dp4 r1.z, v0, c[ a0.x + 34 ]\r\n"
	"  dp4 r1.w, v0, c[ a0.x + 35 ]\r\n"
	"  mov a0.x, r11.z\r\n"
	"  dp4 r2.x, v0, c[ a0.x + 32 ]\r\n"
	"  dp4 r2.y, v0, c[ a0.x + 33 ]\r\n"
	"  dp4 r2.z, v0, c[ a0.x + 34 ]\r\n"
	"  dp4 r2.w, v0, c[ a0.x + 35 ]\r\n"
	"  mov a0.x, r11.w\r\n"
	"  dp4 r3.x, v0, c[ a0.x + 32 ]\r\n"
	"  dp4 r3.y, v0, c[ a0.x + 33 ]\r\n"
	"  dp4 r3.z, v0, c[ a0.x + 34 ]\r\n"
	"  dp4 r3.w, v0, c[ a0.x + 35 ]\r\n"
	"  mul r4,\tr0,  v3.xxxx\r\n"
	"  mad r3,\tr1,  v3.yyyy,  r4\r\n"
	"  mad r4,\tr2,  v3.zzzz,  r3\r\n"
	"  mad r0,\tr2,  r10.xxxx, r4\r\n"
	"  mov oPos, r0\r\n"
	"  mov oD0,\tc9\r\n"
	"  mov oT0.xy, v7\r\n"
	"  mov oT1.xy, v8\r\n"
	"  mov oFog, c10.z";

DWORD g_VsHandle;                       // 0x567a4c

// 0x422660: 1 if the shader is made. near: retail keeps func in ebx and
// usage in ebp, ours the reverse. Tried: the order of the declarations and
// of the assignments, other names.
int CreateVertexShaderMed()
{
	IDirect3DDevice8 *dev;
	LPD3DXBUFFER code;
	DWORD usage;
	DWORD *func;
	HRESULT hr;

	dev = Ghw_GetDevice();
	usage = 0;
	func = NULL;
	if (!g_4c5b5c) {
		dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, TRUE);
		usage = D3DUSAGE_SOFTWAREPROCESSING;
	}
	code = NULL;
	if (SUCCEEDED(D3DXAssembleShader(g_VsText, strlen(g_VsText), D3DXASM_DEBUG, NULL, &code, NULL)))
		func = (DWORD *)code->GetBufferPointer();
	g_VsHandle = 0;
	hr = dev->CreateVertexShader(g_VsDecl, func, &g_VsHandle, usage);
	dev->SetRenderState(D3DRS_SOFTWAREVERTEXPROCESSING, FALSE);
	if (FAILED(hr))
		return 0;
	if (code)
		code->Release();
	return 1;
}
