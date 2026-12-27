/* FlashXP 1.0, interface Win32 x86 minimale. SPDX-License-Identifier: GPL-3.0-only */
typedef unsigned char B;
typedef unsigned short W;
typedef unsigned U;
typedef unsigned long long Q;
typedef void *H;
typedef const char *S;
typedef unsigned long P;
#define API __attribute__((stdcall))
#define BAD ((H)-1L)
#define READ 0x80000000u
#define WRITE 0x40000000u
#define NEW 1u
#define OPEN 3u
#define YESNO 0x134
#define MiB 1048576u
#define LEN(a) (sizeof(a)/sizeof((a)[0]))
#define IS(x,y) (lstrcmpiA((x),(y))==0)
typedef struct {U a;W b,c; B d[8];} Guid;
typedef struct {U cb;Guid guid;U node,other;} Dev;
typedef struct {U cb; char path[1024];} Detail;
typedef struct {U style; int (API *proc)(H,U,P,P);int c1,c2;H inst,icon,cursor,bg;S menu,name;} Wclass;
typedef struct {H win;U msg;P wp,lp;U time;int x,y;U extra;} Msg;
typedef struct {U cb,major,minor,build,platform;char csd[128];W sp,spl;W suite;B product,res;} Ver;
typedef struct {U attr,rest[12];} Finfo;
typedef struct {U type,index,part;} Number;
typedef struct {U size;B port,path,id,lun;} Addr;
typedef struct {U count,pad,disk,pad2; Q offset,length;} Extent;
typedef struct {W len,flags;B route[4];U transfer,timeout,reserved,offset;B prev[8],task[8];W data[256];} Ata;
typedef struct {U head;B sig[8];U timeout,cmd,result,len;B data[4096];} Packet;
typedef struct {B path,id,lun,flags;U block,trimL,trimH,writeL,writeH;} Trim;
_Static_assert(sizeof(Ata)==552 && sizeof(Trim)==24 && sizeof(Packet)==4124 && sizeof(Extent)==32 && sizeof(Ver)==156 && sizeof(Dev)==28,"ABI");
#ifndef MOCK
_Static_assert(sizeof(void*)==4 && sizeof(Wclass)==40,"Win32");
#endif
/* kernel32 */
void API ExitProcess(U) __attribute__((noreturn));
U API GetLastError(void);
int API GetVersionExA(Ver*);
U API SetErrorMode(U);
U API GetLogicalDrives(void);
U API GetDriveTypeA(S);
U API GetWindowsDirectoryA(char*,U);
U API GetSystemDirectoryA(char*,U);
U API GetModuleFileNameA(H,char*,U);
H API GetModuleHandleA(S);
H API CreateFileA(S,U,U,H,U,U,H);
int API GetFileInformationByHandle(H,Finfo*);
U API GetFileAttributesA(S);
int API CreateDirectoryA(S,H);
int API DeleteFileA(S);
int API RemoveDirectoryA(S);
int API CopyFileA(S,S,int);
int API CloseHandle(H);
int API ReadFile(H,void*,U,U*,H);
int API WriteFile(H,const void*,U,U*,H);
int API DeviceIoControl(H,U,void*,U,void*,U,U*,H);
int API GetVolumeNameForVolumeMountPointA(S,char*,U);
int API GetVolumeInformationA(S,char*,U,U*,U*,U*,char*,U);
int API GetDiskFreeSpaceA(S,U*,U*,U*,U*);
int API GetDiskFreeSpaceExA(S,Q*,Q*,Q*);
int API lstrcmpiA(S,S);
int API lstrlenA(S);
char *API lstrcpynA(char*,S,int);
H API VirtualAlloc(H,U,U,U);
int API VirtualFree(H,U,U);
H API CreateMutexA(H,int,S);
H API CreateThread(H,U,U(API*)(H),H,U,U*);
U API GetTickCount(void);
/* user32 */
int wsprintfA(char*,S,...);
int API MessageBoxA(H,S,S,U);
H API LoadCursorA(H,S);
H API LoadIconA(H,S);
W API RegisterClassA(const Wclass*);
H API CreateWindowExA(U,S,S,U,int,int,int,int,H,H,H,H);
int API GetMessageA(Msg*,H,U,U);
int API TranslateMessage(const Msg*);
int API DispatchMessageA(const Msg*);
int API IsDialogMessageA(H,Msg*);
int API DefWindowProcA(H,U,P,P);
void API PostQuitMessage(int);
int API EnableWindow(H,int);
int API SetWindowTextA(H,S);
int API SendMessageA(H,U,P,P);
int API PostMessageA(H,U,P,P);
int API GetSystemMetrics(int);
int API ShowWindow(H,int);
int API UpdateWindow(H);
H API SetFocus(H);
/* shell32 */
int API SHGetFolderPathA(H,int,H,U,char*);
H API ShellExecuteA(H,S,S,S,S,int);
/* gdi32 */
H API CreateFontA(int,int,int,int,int,U,U,U,U,U,U,U,U,S);
/* advapi32 */
B API SystemFunction036(void*,U);
/* setupapi */
H API SetupDiGetClassDevsA(const Guid*,S,H,U);
int API SetupDiEnumDeviceInfo(H,U,Dev*);
int API SetupDiEnumDeviceInterfaces(H,Dev*,const Guid*,U,Dev*);
int API SetupDiGetDeviceInterfaceDetailA(H,Dev*,Detail*,U,U*,Dev*);
int API SetupDiDestroyDeviceInfoList(H);
/* cfgmgr32 */
U API CM_Get_Parent(U*,U,U);
U API CM_Get_DevNode_Registry_PropertyA(U,U,U*,void*,U*,U);
U API CM_Get_Device_IDA(U,char*,U,U);
