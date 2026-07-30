#ifndef WININTERNALS_H
#define WININTERNALS_H

#include <stdint.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winternl.h>

typedef struct _CURDIR   /* Size=0x18 */
{
    /* 0x0000 */ UNICODE_STRING DosPath;
    /* 0x0010 */ void* Handle;
} CURDIR, *PCURDIR;

typedef struct _RTL_DRIVE_LETTER_CURDIR   /* Size=0x18 */
{
    /* 0x0000 */ uint16_t Flags;
    /* 0x0002 */ uint16_t Length;
    /* 0x0004 */ uint32_t TimeStamp;
    /* 0x0008 */ STRING DosPath;
} RTL_DRIVE_LETTER_CURDIR, *PRTL_DRIVE_LETTER_CURDIR;

typedef struct _RTL_USER_PROCESS_PARAMETERS_FULL   /* Size=0x440 */
{
    /* 0x0000 */ uint32_t MaximumLength;
    /* 0x0004 */ uint32_t Length;
    /* 0x0008 */ uint32_t Flags;
    /* 0x000c */ uint32_t DebugFlags;
    /* 0x0010 */ void* ConsoleHandle;
    /* 0x0018 */ uint32_t ConsoleFlags;
    uint32_t Padding;
    /* 0x0020 */ void* StandardInput;
    /* 0x0028 */ void* StandardOutput;
    /* 0x0030 */ void* StandardError;
    /* 0x0038 */ CURDIR CurrentDirectory;
    /* 0x0050 */ UNICODE_STRING DllPath;
    /* 0x0060 */ UNICODE_STRING ImagePathName;
    /* 0x0070 */ UNICODE_STRING CommandLine;
    /* 0x0080 */ void* Environment;
    /* 0x0088 */ uint32_t StartingX;
    /* 0x008c */ uint32_t StartingY;
    /* 0x0090 */ uint32_t CountX;
    /* 0x0094 */ uint32_t CountY;
    /* 0x0098 */ uint32_t CountCharsX;
    /* 0x009c */ uint32_t CountCharsY;
    /* 0x00a0 */ uint32_t FillAttribute;
    /* 0x00a4 */ uint32_t WindowFlags;
    /* 0x00a8 */ uint32_t ShowWindowFlags;
    uint32_t Padding2;
    /* 0x00b0 */ UNICODE_STRING WindowTitle;
    /* 0x00c0 */ UNICODE_STRING DesktopInfo;
    /* 0x00d0 */ UNICODE_STRING ShellInfo;
    /* 0x00e0 */ UNICODE_STRING RuntimeData;
    /* 0x00f0 */ RTL_DRIVE_LETTER_CURDIR CurrentDirectores[32];
    /* 0x03f0 */ uint64_t EnvironmentSize;
    /* 0x03f8 */ uint64_t EnvironmentVersion;
    /* 0x0400 */ void* PackageDependencyData;
    /* 0x0408 */ uint32_t ProcessGroupId;
    /* 0x040c */ uint32_t LoaderThreads;
    /* 0x0410 */ UNICODE_STRING RedirectionDllName;
    /* 0x0420 */ UNICODE_STRING HeapPartitionName;
    /* 0x0430 */ uint64_t* DefaultThreadpoolCpuSetMasks;
    /* 0x0438 */ uint32_t DefaultThreadpoolCpuSetMaskCount;
    /* 0x043c */ uint32_t DefaultThreadpoolThreadMaximum;
} RTL_USER_PROCESS_PARAMETERS_FULL, *PRTL_USER_PROCESS_PARAMETERS_FULL;

typedef struct _PEB_LDR_DATA_FULL   /* Size=0x58 */
{
    /* 0x0000 */ uint32_t Length;
    /* 0x0004 */ unsigned char Initialized;
    unsigned char Padding[3];
    /* 0x0008 */ void* SsHandle;
    /* 0x0010 */ LIST_ENTRY InLoadOrderModuleList;
    /* 0x0020 */ LIST_ENTRY InMemoryOrderModuleList;
    /* 0x0030 */ LIST_ENTRY InInitializationOrderModuleList;
    /* 0x0040 */ void* EntryInProgress;
    /* 0x0048 */ unsigned char ShutdownInProgress;
    unsigned char Padding2[3];
    /* 0x0050 */ void* ShutdownThreadId;
} PEB_LDR_DATA_FULL, *PPEB_LDR_DATA_FULL;

typedef struct _LEAP_SECOND_DATA   /* Size=0x10 */
{
    /* 0x0000 */ unsigned char Enabled;
    /* 0x0004 */ uint32_t Count;
    /* 0x0008 */ LARGE_INTEGER Data[1];
} LEAP_SECOND_DATA, *PLEAP_SECOND_DATA;

typedef struct _PEB_FULL   /* Size=0x7c8 */
{
    /* 0x0000 */ unsigned char InheritedAddressSpace;
    /* 0x0001 */ unsigned char ReadImageFileExecOptions;
    /* 0x0002 */ unsigned char BeingDebugged;
    /* 0x0003 */ unsigned char BitFieldFlags;
    /* 0x0004 */ unsigned char Padding0[4];
    /* 0x0008 */ void* Mutant;
    /* 0x0010 */ void* ImageBaseAddress;
    /* 0x0018 */ PPEB_LDR_DATA_FULL Ldr;
    /* 0x0020 */ PRTL_USER_PROCESS_PARAMETERS_FULL ProcessParameters;
    /* 0x0028 */ void* SubSystemData;
    /* 0x0030 */ void* ProcessHeap;
    /* 0x0038 */ RTL_CRITICAL_SECTION* FastPebLock;
    /* 0x0040 */ SLIST_HEADER* AtlThunkSListPtr;
    /* 0x0048 */ void* IFEOKey;
    /* 0x0050 */ uint32_t CrossProcessFlags;
    /* 0x0054 */ unsigned char Padding1[4];
    /* 0x0058 */ void* KernelCallbackTable;
    /* 0x0060 */ uint32_t SystemReserved;
    /* 0x0064 */ uint32_t AtlThunkSListPtr32;
    /* 0x0068 */ void* ApiSetMap;
    /* 0x0070 */ uint32_t TlsExpansionCounter;
    /* 0x0074 */ unsigned char Padding2[4];
    /* 0x0078 */ void* TlsBitmap;
    /* 0x0080 */ uint32_t TlsBitmapBits[2];
    /* 0x0088 */ void* ReadOnlySharedMemoryBase;
    /* 0x0090 */ void* SharedData;
    /* 0x0098 */ void** ReadOnlyStaticServerData;
    /* 0x00a0 */ void* AnsiCodePageData;
    /* 0x00a8 */ void* OemCodePageData;
    /* 0x00b0 */ void* UnicodeCaseTableData;
    /* 0x00b8 */ uint32_t NumberOfProcessors;
    /* 0x00bc */ uint32_t NtGlobalFlag;
    /* 0x00c0 */ LARGE_INTEGER CriticalSectionTimeout;
    /* 0x00c8 */ uint64_t HeapSegmentReserve;
    /* 0x00d0 */ uint64_t HeapSegmentCommit;
    /* 0x00d8 */ uint64_t HeapDeCommitTotalFreeThreshold;
    /* 0x00e0 */ uint64_t HeapDeCommitFreeBlockThreshold;
    /* 0x00e8 */ uint32_t NumberOfHeaps;
    /* 0x00ec */ uint32_t MaximumNumberOfHeaps;
    /* 0x00f0 */ void** ProcessHeaps;
    /* 0x00f8 */ void* GdiSharedHandleTable;
    /* 0x0100 */ void* ProcessStarterHelper;
    /* 0x0108 */ uint32_t GdiDCAttributeList;
    /* 0x010c */ unsigned char Padding3[4];
    /* 0x0110 */ RTL_CRITICAL_SECTION* LoaderLock;
    /* 0x0118 */ uint32_t OSMajorVersion;
    /* 0x011c */ uint32_t OSMinorVersion;
    /* 0x0120 */ uint16_t OSBuildNumber;
    /* 0x0122 */ uint16_t OSCSDVersion;
    /* 0x0124 */ uint32_t OSPlatformId;
    /* 0x0128 */ uint32_t ImageSubsystem;
    /* 0x012c */ uint32_t ImageSubsystemMajorVersion;
    /* 0x0130 */ uint32_t ImageSubsystemMinorVersion;
    /* 0x0134 */ unsigned char Padding4[4];
    /* 0x0138 */ uint64_t ActiveProcessAffinityMask;
    /* 0x0140 */ uint32_t GdiHandleBuffer[60];
    /* 0x0230 */ void* PostProcessInitRoutine;
    /* 0x0238 */ void* TlsExpansionBitmap;
    /* 0x0240 */ uint32_t TlsExpansionBitmapBits[32];
    /* 0x02c0 */ uint32_t SessionId;
    /* 0x02c4 */ unsigned char Padding5[4];
    /* 0x02c8 */ ULARGE_INTEGER AppCompatFlags;
    /* 0x02d0 */ ULARGE_INTEGER AppCompatFlagsUser;
    /* 0x02d8 */ void* pShimData;
    /* 0x02e0 */ void* AppCompatInfo;
    /* 0x02e8 */ UNICODE_STRING CSDVersion;
    /* 0x02f8 */ void* ActivationContextData;
    /* 0x0300 */ void* ProcessAssemblyStorageMap;
    /* 0x0308 */ void* SystemDefaultActivationContextData;
    /* 0x0310 */ void* SystemAssemblyStorageMap;
    /* 0x0318 */ uint64_t MinimumStackCommit;
    /* 0x0320 */ void* SparePointers[4];
    /* 0x0340 */ uint32_t SpareUlongs[5];
    uint32_t PaddingSpareUlongs;
    /* 0x0358 */ void* WerRegistrationData;
    /* 0x0360 */ void* WerShipAssertPtr;
    /* 0x0368 */ void* pUnused;
    /* 0x0370 */ void* pImageHeaderHash;
    /* 0x0378 */ uint32_t TracingFlags;
    /* 0x037c */ unsigned char Padding6[4];
    /* 0x0380 */ uint64_t CsrServerReadOnlySharedMemoryBase;
    /* 0x0388 */ uint64_t TppWorkerpListLock;
    /* 0x0390 */ LIST_ENTRY TppWorkerpList;
    /* 0x03a0 */ void* WaitOnAddressHashTable[128];
    /* 0x07a0 */ void* TelemetryCoverageHeader;
    /* 0x07a8 */ uint32_t CloudFileFlags;
    /* 0x07ac */ uint32_t CloudFileDiagFlags;
    /* 0x07b0 */ char PlaceholderCompatibilityMode;
    /* 0x07b1 */ char PlaceholderCompatibilityModeReserved[7];
    /* 0x07b8 */ PLEAP_SECOND_DATA LeapSecondData;
    /* 0x07c0 */ uint32_t LeapSecondFlags;
    /* 0x07c4 */ uint32_t NtGlobalFlag2;
} PEB_FULL, *PPEB_FULL;

typedef struct _RTL_ACTIVATION_CONTEXT_STACK_FRAME   /* Size=0x18 */
{
    /* 0x0000 */ struct _RTL_ACTIVATION_CONTEXT_STACK_FRAME* Previous;
    /* 0x0008 */ void* ActivationContext;
    /* 0x0010 */ uint32_t Flags;
} RTL_ACTIVATION_CONTEXT_STACK_FRAME, *PRTL_ACTIVATION_CONTEXT_STACK_FRAME;

typedef struct _ACTIVATION_CONTEXT_STACK   /* Size=0x28 */
{
    /* 0x0000 */ PRTL_ACTIVATION_CONTEXT_STACK_FRAME ActiveFrame;
    /* 0x0008 */ LIST_ENTRY FrameListCache;
    /* 0x0018 */ uint32_t Flags;
    /* 0x001c */ uint32_t NextCookieSequenceNumber;
    /* 0x0020 */ uint32_t StackId;
    uint32_t Padding;
} ACTIVATION_CONTEXT_STACK, *PACTIVATION_CONTEXT_STACK;

typedef struct _GDI_TEB_BATCH   /* Size=0x4e8 */
{
    /* 0x0000 */ uint32_t Offset;
    uint32_t Padding;
    /* 0x0008 */ uint64_t HDC;
    /* 0x0010 */ uint32_t Buffer[310];
} GDI_TEB_BATCH, *PGDI_TEB_BATCH;

typedef struct _TEB_ACTIVE_FRAME_CONTEXT   /* Size=0x10 */
{
    /* 0x0000 */ uint32_t Flags;
    /* 0x0008 */ char* FrameName;
} TEB_ACTIVE_FRAME_CONTEXT, *PTEB_ACTIVE_FRAME_CONTEXT;

typedef struct _TEB_ACTIVE_FRAME   /* Size=0x18 */
{
    /* 0x0000 */ uint32_t Flags;
    uint32_t Padding;
    /* 0x0008 */ struct _TEB_ACTIVE_FRAME* Previous;
    /* 0x0010 */ TEB_ACTIVE_FRAME_CONTEXT* Context;
} TEB_ACTIVE_FRAME, PTEB_ACTIVE_FRAME;

typedef struct _TEB_FULL   /* Size=0x1838 */
{
    /* 0x0000 */ NT_TIB NtTib;
    /* 0x0038 */ void* EnvironmentPointer;
    /* 0x0040 */ CLIENT_ID ClientId;
    /* 0x0050 */ void* ActiveRpcHandle;
    /* 0x0058 */ void* ThreadLocalStoragePointer;
    /* 0x0060 */ PEB* ProcessEnvironmentBlock;
    /* 0x0068 */ uint32_t LastErrorValue;
    /* 0x006c */ uint32_t CountOfOwnedCriticalSections;
    /* 0x0070 */ void* CsrClientThread;
    /* 0x0078 */ void* Win32ThreadInfo;
    /* 0x0080 */ uint32_t User32Reserved[26];
    /* 0x00e8 */ uint32_t UserReserved[5];
    uint32_t Padding;
    /* 0x0100 */ void* WOW32Reserved;
    /* 0x0108 */ uint32_t CurrentLocale;
    /* 0x010c */ uint32_t FpSoftwareStatusRegister;
    /* 0x0110 */ void* ReservedForDebuggerInstrumentation[16];
    /* 0x0190 */ void* SystemReserved1[30];
    /* 0x0280 */ char PlaceholderCompatibilityMode;
    /* 0x0281 */ unsigned char PlaceholderHydrationAlwaysExplicit;
    /* 0x0282 */ char PlaceholderReserved[10];
    /* 0x028c */ uint32_t ProxiedProcessId;
    /* 0x0290 */ ACTIVATION_CONTEXT_STACK _ActivationStack;
    /* 0x02b8 */ unsigned char WorkingOnBehalfTicket[8];
    /* 0x02c0 */ int32_t ExceptionCode;
    /* 0x02c4 */ unsigned char Padding0[4];
    /* 0x02c8 */ ACTIVATION_CONTEXT_STACK* ActivationContextStackPointer;
    /* 0x02d0 */ uint64_t InstrumentationCallbackSp;
    /* 0x02d8 */ uint64_t InstrumentationCallbackPreviousPc;
    /* 0x02e0 */ uint64_t InstrumentationCallbackPreviousSp;
    /* 0x02e8 */ uint32_t TxFsContext;
    /* 0x02ec */ unsigned char InstrumentationCallbackDisabled;
    /* 0x02ed */ unsigned char UnalignedLoadStoreExceptions;
    /* 0x02ee */ unsigned char Padding1[2];
    /* 0x02f0 */ GDI_TEB_BATCH GdiTebBatch;
    /* 0x07d8 */ CLIENT_ID RealClientId;
    /* 0x07e8 */ void* GdiCachedProcessHandle;
    /* 0x07f0 */ uint32_t GdiClientPID;
    /* 0x07f4 */ uint32_t GdiClientTID;
    /* 0x07f8 */ void* GdiThreadLocalInfo;
    /* 0x0800 */ uint64_t Win32ClientInfo[62];
    /* 0x09f0 */ void* glDispatchTable[233];
    /* 0x1138 */ uint64_t glReserved1[29];
    /* 0x1220 */ void* glReserved2;
    /* 0x1228 */ void* glSectionInfo;
    /* 0x1230 */ void* glSection;
    /* 0x1238 */ void* glTable;
    /* 0x1240 */ void* glCurrentRC;
    /* 0x1248 */ void* glContext;
    /* 0x1250 */ uint32_t LastStatusValue;
    /* 0x1254 */ unsigned char Padding2[4];
    /* 0x1258 */ UNICODE_STRING StaticUnicodeString;
    /* 0x1268 */ wchar_t StaticUnicodeBuffer[261];
    /* 0x1472 */ unsigned char Padding3[6];
    /* 0x1478 */ void* DeallocationStack;
    /* 0x1480 */ void* TlsSlots[64];
    /* 0x1680 */ LIST_ENTRY TlsLinks;
    /* 0x1690 */ void* Vdm;
    /* 0x1698 */ void* ReservedForNtRpc;
    /* 0x16a0 */ void* DbgSsReserved[2];
    /* 0x16b0 */ uint32_t HardErrorMode;
    /* 0x16b4 */ unsigned char Padding4[4];
    /* 0x16b8 */ void* Instrumentation[11];
    /* 0x1710 */ GUID ActivityId;
    /* 0x1720 */ void* SubProcessTag;
    /* 0x1728 */ void* PerflibData;
    /* 0x1730 */ void* EtwTraceData;
    /* 0x1738 */ void* WinSockData;
    /* 0x1740 */ uint32_t GdiBatchCount;
    /* 0x1744 */ PROCESSOR_NUMBER CurrentIdealProcessor;
    /* 0x1748 */ uint32_t GuaranteedStackBytes;
    /* 0x174c */ unsigned char Padding5[4];
    /* 0x1750 */ void* ReservedForPerf;
    /* 0x1758 */ void* ReservedForOle;
    /* 0x1760 */ uint32_t WaitingOnLoaderLock;
    /* 0x1764 */ unsigned char Padding6[4];
    /* 0x1768 */ void* SavedPriorityState;
    /* 0x1770 */ uint64_t ReservedForCodeCoverage;
    /* 0x1778 */ void* ThreadPoolData;
    /* 0x1780 */ void** TlsExpansionSlots;
    /* 0x1788 */ void* DeallocationBStore;
    /* 0x1790 */ void* BStoreLimit;
    /* 0x1798 */ uint32_t MuiGeneration;
    /* 0x179c */ uint32_t IsImpersonating;
    /* 0x17a0 */ void* NlsCache;
    /* 0x17a8 */ void* pShimData;
    /* 0x17b0 */ uint32_t HeapData;
    /* 0x17b4 */ unsigned char Padding7[4];
    /* 0x17b8 */ void* CurrentTransactionHandle;
    /* 0x17c0 */ TEB_ACTIVE_FRAME* ActiveFrame;
    /* 0x17c8 */ void* FlsData;
    /* 0x17d0 */ void* PreferredLanguages;
    /* 0x17d8 */ void* UserPrefLanguages;
    /* 0x17e0 */ void* MergedPrefLanguages;
    /* 0x17e8 */ uint32_t MuiImpersonation;
    /* 0x17ec */ uint16_t CrossTebFlags;
    /* 0x17ee */ uint16_t SameTebFlags;
    /* 0x17f0 */ void* TxnScopeEnterCallback;
    /* 0x17f8 */ void* TxnScopeExitCallback;
    /* 0x1800 */ void* TxnScopeContext;
    /* 0x1808 */ uint32_t LockCount;
    /* 0x180c */ int32_t WowTebOffset;
    /* 0x1810 */ void* ResourceRetValue;
    /* 0x1818 */ void* ReservedForWdf;
    /* 0x1820 */ uint64_t ReservedForCrt;
    /* 0x1828 */ GUID EffectiveContainerId;
} TEB_FULL, *PTEB_FULL;

#endif