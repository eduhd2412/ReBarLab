/* H110-PLUS P8, modified from eduhd2412/ReBarLab 1.3. See LICENSE. Only H1108.ON + prior probe enables one attempt. */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>

typedef uint8_t  UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef int64_t  INT64;
typedef uint64_t UINTN;
typedef uint16_t CHAR16;
typedef uint8_t  BOOLEAN;
typedef UINTN    EFI_STATUS;
typedef void    *EFI_HANDLE;

#define EFIAPI __attribute__((ms_abi))
#define EFI_ERROR(s)          (((INT64)(s)) < 0)
#define EFIERR(n)             (0x8000000000000000ULL | (n))
#define EFI_SUCCESS           0
#define EFI_INVALID_PARAMETER EFIERR(2)
#define EFI_UNSUPPORTED       EFIERR(3)
#define EFI_BUFFER_TOO_SMALL  EFIERR(5)
#define EFI_NOT_FOUND         EFIERR(14)
#define EFI_ACCESS_DENIED     EFIERR(15)

typedef struct { UINT32 D1; UINT16 D2; UINT16 D3; UINT8 D4[8]; } EFI_GUID;
typedef struct { UINT64 Signature; UINT32 Revision; UINT32 HeaderSize; UINT32 CRC32; UINT32 Reserved; } EFI_TABLE_HEADER;

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
  void *Reset;
  EFI_STATUS (EFIAPI *OutputString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This, CHAR16 *String);
  void *TestString; void *QueryMode; void *SetMode; void *SetAttribute;
  void *ClearScreen; void *SetCursorPosition; void *EnableCursor; void *Mode;
};

typedef struct {
  EFI_TABLE_HEADER Hdr;
  void *RaiseTPL; void *RestoreTPL;
  void *AllocatePages; void *FreePages;
  EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN *Size, void *Map, UINTN *Key, UINTN *DescSize, UINT32 *DescVer);
  EFI_STATUS (EFIAPI *AllocatePool)(UINT32 Type, UINTN Size, void **Buffer);
  EFI_STATUS (EFIAPI *FreePool)(void *Buffer);
  void *CreateEvent; void *SetTimer; void *WaitForEvent; void *SignalEvent; void *CloseEvent; void *CheckEvent;
  void *InstallProtocolInterface; void *ReinstallProtocolInterface; void *UninstallProtocolInterface;
  EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE Handle, EFI_GUID *Protocol, void **Interface);
  void *Reserved; void *RegisterProtocolNotify; void *LocateHandle; void *LocateDevicePath; void *InstallConfigurationTable;
  EFI_STATUS (EFIAPI *LoadImage)(BOOLEAN BootPolicy, EFI_HANDLE Parent, void *DevicePath, void *Src, UINTN SrcSize, EFI_HANDLE *Image);
  EFI_STATUS (EFIAPI *StartImage)(EFI_HANDLE Image, UINTN *ExitDataSize, CHAR16 **ExitData);
  void *Exit; void *UnloadImage; void *ExitBootServices; void *GetNextMonotonicCount;
  EFI_STATUS (EFIAPI *Stall)(UINTN Microseconds);
  EFI_STATUS (EFIAPI *SetWatchdogTimer)(UINTN Timeout, UINT64 Code, UINTN DataSize, CHAR16 *Data);
  void *ConnectController; void *DisconnectController;
  void *OpenProtocol; void *CloseProtocol; void *OpenProtocolInformation; void *ProtocolsPerHandle;
  EFI_STATUS (EFIAPI *LocateHandleBuffer)(UINT32 SearchType, EFI_GUID *Protocol, void *SearchKey, UINTN *NoHandles, EFI_HANDLE **Buffer);
  void *LocateProtocol;
} EFI_BOOT_SERVICES;

typedef struct {
  EFI_TABLE_HEADER Hdr;
  CHAR16 *FirmwareVendor; UINT32 FirmwareRevision;
  EFI_HANDLE ConsoleInHandle; void *ConIn;
  EFI_HANDLE ConsoleOutHandle; EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *ConOut;
  EFI_HANDLE StandardErrorHandle; void *StdErr;
  void *RuntimeServices; EFI_BOOT_SERVICES *BootServices;
  UINTN NumberOfTableEntries; void *ConfigurationTable;
} EFI_SYSTEM_TABLE;

typedef struct {
  UINT32 Revision; EFI_HANDLE ParentHandle; EFI_SYSTEM_TABLE *SystemTable; EFI_HANDLE DeviceHandle; void *FilePath;
} EFI_LOADED_IMAGE_PROTOCOL;

typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
struct EFI_FILE_PROTOCOL {
  UINT64 Revision;
  EFI_STATUS (EFIAPI *Open)(EFI_FILE_PROTOCOL *This, EFI_FILE_PROTOCOL **New, CHAR16 *Name, UINT64 Mode, UINT64 Attr);
  EFI_STATUS (EFIAPI *Close)(EFI_FILE_PROTOCOL *This);
  EFI_STATUS (EFIAPI *Delete)(EFI_FILE_PROTOCOL *This);
  EFI_STATUS (EFIAPI *Read)(EFI_FILE_PROTOCOL *This, UINTN *Size, void *Buffer);
  EFI_STATUS (EFIAPI *Write)(EFI_FILE_PROTOCOL *This, UINTN *Size, void *Buffer);
  EFI_STATUS (EFIAPI *GetPosition)(EFI_FILE_PROTOCOL *This, UINT64 *Pos);
  EFI_STATUS (EFIAPI *SetPosition)(EFI_FILE_PROTOCOL *This, UINT64 Pos);
  void *GetInfo; void *SetInfo; void *Flush;
};
typedef struct EFI_SFS EFI_SFS;
struct EFI_SFS { UINT64 Revision; EFI_STATUS (EFIAPI *OpenVolume)(EFI_SFS *This, EFI_FILE_PROTOCOL **Root); };

typedef struct { EFI_GUID VendorGuid; void *VendorTable; } EFI_CONFIGURATION_TABLE;

typedef struct EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL;
struct EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL {
  EFI_HANDLE ParentHandle; void *PollMem; void *PollIo;
  struct { void *Read; void *Write; } Mem; struct { void *Read; void *Write; } Io; struct { void *Read; void *Write; } Pci;
  void *CopyMem; void *Map; void *Unmap; void *AllocateBuffer; void *FreeBuffer; void *Flush; void *GetAttributes; void *SetAttributes;
  EFI_STATUS (EFIAPI *Configuration)(EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *This, void **Resources);
  UINT32 SegmentNumber;
};

typedef struct EFI_PCI_IO_PROTOCOL EFI_PCI_IO_PROTOCOL;
typedef EFI_STATUS (EFIAPI *PCI_CFG_FN)(EFI_PCI_IO_PROTOCOL *This, UINT32 Width, UINT32 Offset, UINTN Count, void *Buffer);
struct EFI_PCI_IO_PROTOCOL {
  void *PollMem; void *PollIo;
  struct { void *Read; void *Write; } Mem;
  struct { void *Read; void *Write; } Io;
  struct { PCI_CFG_FN Read; PCI_CFG_FN Write; } Pci;
  void *CopyMem; void *Map; void *Unmap; void *AllocateBuffer; void *FreeBuffer; void *Flush;
  EFI_STATUS (EFIAPI *GetLocation)(EFI_PCI_IO_PROTOCOL *This, UINTN *Seg, UINTN *Bus, UINTN *Dev, UINTN *Func);
  void *Attributes;
  EFI_STATUS (EFIAPI *GetBarAttributes)(EFI_PCI_IO_PROTOCOL *This, UINT8 BarIndex, UINT64 *Supports, void **Resources);
  void *SetBarAttributes; UINT64 RomSize; void *RomImage;
};

/* Comprobaciones de disposicion segun la especificacion UEFI (x86-64) */
_Static_assert(offsetof(EFI_SYSTEM_TABLE, BootServices) == 0x60, "BootServices");
_Static_assert(offsetof(EFI_BOOT_SERVICES, GetMemoryMap) == 0x38, "GetMemoryMap");
_Static_assert(offsetof(EFI_BOOT_SERVICES, AllocatePool) == 0x40, "AllocatePool");
_Static_assert(offsetof(EFI_BOOT_SERVICES, FreePool) == 0x48, "FreePool");
_Static_assert(offsetof(EFI_BOOT_SERVICES, HandleProtocol) == 0x98, "HandleProtocol");
_Static_assert(offsetof(EFI_BOOT_SERVICES, LoadImage) == 0xC8, "LoadImage");
_Static_assert(offsetof(EFI_BOOT_SERVICES, StartImage) == 0xD0, "StartImage");
_Static_assert(offsetof(EFI_BOOT_SERVICES, Stall) == 0xF8, "Stall");
_Static_assert(offsetof(EFI_BOOT_SERVICES, SetWatchdogTimer) == 0x100, "SetWatchdogTimer");
_Static_assert(offsetof(EFI_BOOT_SERVICES, LocateHandleBuffer) == 0x138, "LocateHandleBuffer");
_Static_assert(offsetof(EFI_PCI_IO_PROTOCOL, Pci) == 0x30, "PciIo.Pci");
_Static_assert(offsetof(EFI_PCI_IO_PROTOCOL, GetLocation) == 0x70, "PciIo.GetLocation");
_Static_assert(offsetof(EFI_PCI_IO_PROTOCOL, GetBarAttributes) == 0x80, "PciIo.GetBarAttributes");
_Static_assert(offsetof(EFI_LOADED_IMAGE_PROTOCOL, DeviceHandle) == 0x18, "LoadedImage.DeviceHandle");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, NumberOfTableEntries) == 0x68, "NumberOfTableEntries");
_Static_assert(offsetof(EFI_SYSTEM_TABLE, ConfigurationTable) == 0x70, "ConfigurationTable");
_Static_assert(offsetof(EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL, Configuration) == 0x88, "RootBridgeIo.Configuration");
_Static_assert(offsetof(EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL, SegmentNumber) == 0x90, "RootBridgeIo.SegmentNumber");

static EFI_GUID gLoadedImageGuid = {0x5B1B31A1, 0x9562, 0x11D2, {0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B}};
static EFI_GUID gPciIoGuid       = {0x4CF5B200, 0x68B8, 0x4CA5, {0x9E, 0xEC, 0xB2, 0x3E, 0x3F, 0x50, 0x02, 0x9A}};
static EFI_GUID gSfsGuid         = {0x964E5B22, 0x6459, 0x11D2, {0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B}};
static EFI_GUID gDevPathGuid     = {0x09576E91, 0x6D3F, 0x11D2, {0x8E, 0x39, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B}};
static EFI_GUID gRbIoGuid        = {0x2F707EBB, 0x4A1A, 0x11D4, {0x9A, 0x38, 0x00, 0x90, 0x27, 0x3F, 0xC1, 0x4D}};
static EFI_GUID gGopGuid         = {0x9042A9DE, 0x23DC, 0x4A38, {0x96, 0xFB, 0x7A, 0xDE, 0xD0, 0x80, 0x51, 0x6A}};
static EFI_GUID gAcpi20Guid      = {0x8868E871, 0xE4F1, 0x11D3, {0xBC, 0x22, 0x00, 0x80, 0xC7, 0x3C, 0x88, 0x81}};
static EFI_GUID gAcpi10Guid      = {0xEB9D2D30, 0x2D88, 0x11D3, {0x9A, 0x16, 0x00, 0x90, 0x27, 0x3F, 0xC1, 0x4D}};

#define FILE_READ   1ULL
#define FILE_WRITE  2ULL
#define FILE_CREATE 0x8000000000000000ULL

/* ------------------------------------------------------------------ */
/* Utilidades sin libc                                                  */
/* ------------------------------------------------------------------ */
#ifndef HOST_TEST
__attribute__((optnone)) void *memset(void *d, int c, size_t n) { unsigned char *p = d; while (n--) *p++ = (unsigned char)c; return d; }
__attribute__((optnone)) void *memcpy(void *d, const void *s, size_t n) { unsigned char *p = d; const unsigned char *q = s; while (n--) *p++ = *q++; return d; }
#endif

static EFI_SYSTEM_TABLE *gST;
static EFI_BOOT_SERVICES *gBS;
static EFI_HANDLE gImage;
static EFI_HANDLE gOurDevice;
static EFI_FILE_PROTOCOL *gRoot;

#define U(x) ((UINT64)(x))

static void PutCh(char **p, char *end, char c) { if (*p < end) { **p = c; (*p)++; } }
static void PutNum(char **p, char *end, UINT64 v, UINT64 base, int width, char pad, int neg) {
  char t[24]; int n = 0;
  if (v == 0) t[n++] = '0';
  while (v) { int d = (int)(v % base); t[n++] = (char)(d < 10 ? '0' + d : 'A' + d - 10); v /= base; }
  if (neg) t[n++] = '-';
  while (n < width && n < 23) t[n++] = pad;
  while (n) PutCh(p, end, t[--n]);
}
/* %s %d %u %x %X (+ ancho y 0). Todos los enteros se pasan como UINT64/INT64. */
static void VFmt(char *dst, UINTN cap, const char *f, va_list ap) {
  char *p = dst, *end = dst + cap - 1;
  for (; *f; f++) {
    if (*f != '%') { PutCh(&p, end, *f); continue; }
    f++;
    char pad = ' '; int w = 0;
    if (*f == '0') { pad = '0'; f++; }
    while (*f >= '0' && *f <= '9') { w = w * 10 + (*f - '0'); f++; }
    while (*f == 'l') f++;
    if (*f == 's') { const char *s = va_arg(ap, const char *); if (!s) s = "(null)"; while (*s) PutCh(&p, end, *s++); }
    else if (*f == 'd') { INT64 v = va_arg(ap, INT64); if (v < 0) PutNum(&p, end, (UINT64)(-v), 10, w, pad, 1); else PutNum(&p, end, (UINT64)v, 10, w, pad, 0); }
    else if (*f == 'u') { PutNum(&p, end, va_arg(ap, UINT64), 10, w, pad, 0); }
    else if (*f == 'x' || *f == 'X') { PutNum(&p, end, va_arg(ap, UINT64), 16, w, pad, 0); }
    else if (*f == '%') { PutCh(&p, end, '%'); }
    else { PutCh(&p, end, '?'); }
    if (!*f) break;
  }
  *p = 0;
}

static void Fmt(char *dst, UINTN cap, const char *fmt, ...) { va_list ap; va_start(ap, fmt); VFmt(dst, cap, fmt, ap); va_end(ap); }

/* ------------------------------------------------------------------ */
/* Registro (consola + archivo)                                          */
/* ------------------------------------------------------------------ */
static char  gLog[49152];
static UINTN gLogLen;
static int   gQuiet;        /* 1 = no escribir en consola (la GPU esta con la decodificacion apagada) */
    /* posicion del log donde empezo el silencio */
static int   gIncomplete;   /* 1 = el inventario (PCI/memoria) quedo recortado: no fiarse */

static void Con(const char *s) {
  if (!gST || !gST->ConOut || !gST->ConOut->OutputString) return;
  CHAR16 b[128]; UINTN n = 0;
  for (; *s; s++) {
    if (n > 120) { b[n] = 0; gST->ConOut->OutputString(gST->ConOut, b); n = 0; }
    if (*s == '\n') b[n++] = (CHAR16)'\r';
    b[n++] = (CHAR16)(unsigned char)*s;
  }
  b[n] = 0;
  if (n) gST->ConOut->OutputString(gST->ConOut, b);
}
static void Log(const char *fmt, ...) {
  char line[300]; va_list ap;
  va_start(ap, fmt); VFmt(line, sizeof line, fmt, ap); va_end(ap);
  UINTN i = 0;
  while (line[i] && gLogLen < sizeof gLog - 2) gLog[gLogLen++] = line[i++];
  if (gLogLen < sizeof gLog - 2) gLog[gLogLen++] = '\n';
  gLog[gLogLen] = 0;
  if (!gQuiet) { Con(line); Con("\n"); }
}
static void FlushLog(void) {
  if (!gRoot) return;
  EFI_FILE_PROTOCOL *f = 0;
  if (!EFI_ERROR(gRoot->Open(gRoot, &f, (CHAR16 *)u"rebar.log", FILE_READ | FILE_WRITE, 0)) && f) f->Delete(f);
  f = 0;
  if (EFI_ERROR(gRoot->Open(gRoot, &f, (CHAR16 *)u"rebar.log", FILE_READ | FILE_WRITE | FILE_CREATE, 0)) || !f) return;
  UINTN n = gLogLen; f->Write(f, &n, gLog); f->Close(f);
}
static void Pause(int seconds) { for (int i = 0; i < seconds; i++) gBS->Stall(1000000); }

/* ------------------------------------------------------------------ */
/* Configuracion                                                         */
/* ------------------------------------------------------------------ */
typedef struct { int apply; int size; int maxsize; int chain; int pause; int allowmove; UINT32 vendor; } CFG;
static CFG gCfg = {0, 10, 11, 1, 6, 0, 0x1002};
static int gWriteEnabled;


typedef struct { EFI_HANDLE H; EFI_PCI_IO_PROTOCOL *Io; UINTN Seg, Bus, Dev, Func; UINT16 Ven, Did; UINT8 Class, Sub, Hdr; } PCIDEV;
static PCIDEV gDev[160];
static UINTN gNDev;

/* Configuracion extendida (>= 0x100): algunos firmwares (p. ej. AMI Aptio IV) no la entregan por PciIo.
   En ese caso se accede por MMCONFIG (ECAM), cuya base sale de la tabla ACPI MCFG o del PCIEXBAR del chipset. */
typedef struct { UINT64 base; UINT32 seg, sb, eb; } ECAM;
static ECAM gEcam[4]; static int gNEcam;
static int  gEcamOn;                         /* 1 = los accesos >= 0x100 van por MMCONFIG */
static const char *gEcamSrc;                /* se asigna antes de usarse (sin inicializador: evitaria una reubicacion) */
static UINT32 MmRd32(UINT64 a) { return *(volatile UINT32 *)(UINTN)a; }
static void   MmWr32(UINT64 a, UINT32 v) { *(volatile UINT32 *)(UINTN)a = v; }
static UINT32 (*gMmRd)(UINT64);              /* NULL = acceso directo; las pruebas los sustituyen (sin reubicaciones en el .efi) */
static void   (*gMmWr)(UINT64, UINT32);
static UINT32 MmR(UINT64 a) { return gMmRd ? gMmRd(a) : MmRd32(a); }
static void   MmW(UINT64 a, UINT32 v) { if (gMmWr) gMmWr(a, v); else MmWr32(a, v); }
static UINT64 EcamAddr(PCIDEV *d, UINT32 off) {
  for (int i = 0; i < gNEcam; i++) {
    if (d->Seg != gEcam[i].seg || d->Bus < gEcam[i].sb || d->Bus > gEcam[i].eb) continue;
    return gEcam[i].base + ((((UINT64)(d->Bus - gEcam[i].sb)) << 20) | (((UINT64)d->Dev) << 15) | (((UINT64)d->Func) << 12) | off);
  }
  return 0;
}
static UINT32 R32(PCIDEV *d, UINT32 off) {
  if (off >= 0x100 && gEcamOn) { UINT64 a = EcamAddr(d, off); return a ? MmR(a) : 0xFFFFFFFFu; }
  UINT32 v = 0xFFFFFFFFu; d->Io->Pci.Read(d->Io, 2, off, 1, &v); return v;
}
static UINT16 R16(PCIDEV *d, UINT32 off) { UINT16 v = 0xFFFFu; d->Io->Pci.Read(d->Io, 1, off, 1, &v); return v; }
static EFI_STATUS W32(PCIDEV *d, UINT32 off, UINT32 v) {
  if (!gWriteEnabled) { Log("  [BLOQUEADO] escritura PCI %02X:%02X.%X +0x%X (modo solo lectura)", U(d->Bus), U(d->Dev), U(d->Func), U(off)); return EFI_ACCESS_DENIED; }
  if (off >= 0x100 && gEcamOn) { UINT64 a = EcamAddr(d, off); if (!a) return EFI_UNSUPPORTED; MmW(a, v); return EFI_SUCCESS; }
  return d->Io->Pci.Write(d->Io, 2, off, 1, &v);
}
static EFI_STATUS W16(PCIDEV *d, UINT32 off, UINT16 v) {
  if (!gWriteEnabled) { Log("  [BLOQUEADO] escritura PCI %02X:%02X.%X +0x%X (modo solo lectura)", U(d->Bus), U(d->Dev), U(d->Func), U(off)); return EFI_ACCESS_DENIED; }
  return d->Io->Pci.Write(d->Io, 1, off, 1, &v);
}
static UINT64 Rd64(const UINT8 *p) { UINT64 v = 0; for (int i = 7; i >= 0; i--) v = (v << 8) | p[i]; return v; }

/* Informacion de un BAR segun la cache del PciBus (tamanio real) */
static int GetBarInfo(PCIDEV *d, int idx, UINT64 *base, UINT64 *len, int *isMem, int *pref, int *wide) {
  UINT64 sup = 0; void *res = 0;
  if (EFI_ERROR(d->Io->GetBarAttributes(d->Io, (UINT8)idx, &sup, &res)) || !res) return 0;
  const UINT8 *p = (const UINT8 *)res; int ok = 0;
  if (p[0] == 0x8A) {
    *isMem = (p[3] == 0);
    *pref  = ((p[5] & 0x06) == 0x06);
    *wide  = (Rd64(p + 6) == 64);
    *base  = Rd64(p + 14);
    *len   = Rd64(p + 38);
    ok = (*len > 0);
  }
  gBS->FreePool(res);
  return ok;
}

/* El PciBus de cada firmware numera los BAR a su manera (EDK2: por registro; AMI: BAR de 64 bits cuenta como uno).
   Por eso el tamano se busca por DIRECCION BASE, no por indice. */
static int BarLenByBase(PCIDEV *d, UINT64 base, UINT64 *len) {
  for (int i = 0; i < 6; i++) {
    UINT64 b, l; int im, pf, wd;
    if (GetBarInfo(d, i, &b, &l, &im, &pf, &wd) && im && b == base) { *len = l; return 1; }
  }
  return 0;
}

static UINT32 Rd32p(const UINT8 *p) { return (UINT32)p[0] | ((UINT32)p[1] << 8) | ((UINT32)p[2] << 16) | ((UINT32)p[3] << 24); }
static int SigEq(const UINT8 *p, const char *s) { for (int i = 0; i < 4; i++) if (p[i] != (UINT8)s[i]) return 0; return 1; }
static int GuidEq(const EFI_GUID *a, const EFI_GUID *b) {
  const UINT8 *x = (const UINT8 *)a, *y = (const UINT8 *)b;
  for (UINTN i = 0; i < sizeof(EFI_GUID); i++) if (x[i] != y[i]) return 0;
  return 1;
}

/* Base de MMCONFIG segun la tabla ACPI MCFG */
static void FindMcfg(void) {
  gNEcam = 0;
  if (!gST || !gST->ConfigurationTable) return;
  EFI_CONFIGURATION_TABLE *ct = (EFI_CONFIGURATION_TABLE *)gST->ConfigurationTable;
  const UINT8 *rsdp = 0;
  for (UINTN i = 0; i < gST->NumberOfTableEntries && !rsdp; i++) if (GuidEq(&ct[i].VendorGuid, &gAcpi20Guid)) rsdp = (const UINT8 *)ct[i].VendorTable;
  for (UINTN i = 0; i < gST->NumberOfTableEntries && !rsdp; i++) if (GuidEq(&ct[i].VendorGuid, &gAcpi10Guid)) rsdp = (const UINT8 *)ct[i].VendorTable;
  if (!rsdp) return;
  const char *sig = "RSD PTR "; for (int i = 0; i < 8; i++) if (rsdp[i] != (UINT8)sig[i]) return;
  const UINT8 *root = 0; int w = 4;
  if (rsdp[15] >= 2 && Rd64(rsdp + 24)) { root = (const UINT8 *)(UINTN)Rd64(rsdp + 24); w = 8; if (!SigEq(root, "XSDT")) root = 0; }
  if (!root) { root = (const UINT8 *)(UINTN)Rd32p(rsdp + 16); w = 4; if (!root || !SigEq(root, "RSDT")) return; }
  UINT32 len = Rd32p(root + 4);
  if (len < 36 || len > 0x10000) return;
  UINTN n = (len - 36) / (UINTN)w;
  for (UINTN i = 0; i < n && i < 128; i++) {
    UINT64 tp = (w == 8) ? Rd64(root + 36 + 8 * i) : (UINT64)Rd32p(root + 36 + 4 * i);
    if (!tp) continue;
    const UINT8 *t = (const UINT8 *)(UINTN)tp;
    if (!SigEq(t, "MCFG")) continue;
    UINT32 tl = Rd32p(t + 4);
    if (tl < 44 + 16 || tl > 0x1000) return;
    for (UINT32 o = 44; o + 16 <= tl && gNEcam < 4; o += 16) {
      gEcam[gNEcam].base = Rd64(t + o); gEcam[gNEcam].seg = (UINT32)t[o + 8] | ((UINT32)t[o + 9] << 8);
      gEcam[gNEcam].sb = t[o + 10]; gEcam[gNEcam].eb = t[o + 11]; gNEcam++;
    }
    return;
  }
}

/* Alternativa para chipsets Intel: PCIEXBAR del host bridge 00:00.0 (registro 0x60) */
static void TryPciexbar(void) {
  gNEcam = 0;
  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *d = &gDev[i];
    if (d->Bus != 0 || d->Dev != 0 || d->Func != 0 || d->Ven != 0x8086) continue;
    UINT32 lo = R32(d, 0x60), hi = R32(d, 0x64);
    if (lo == 0xFFFFFFFFu || !(lo & 1)) return;
    int l = (int)((lo >> 1) & 3);
    UINT64 mask = (l == 0) ? 0x7FF0000000ULL : (l == 1) ? 0x7FF8000000ULL : (l == 2) ? 0x7FFC000000ULL : 0;
    if (!mask) return;
    gEcam[0].base = (((UINT64)hi << 32) | lo) & mask; gEcam[0].seg = 0; gEcam[0].sb = 0; gEcam[0].eb = (l == 0) ? 255 : (l == 1) ? 127 : 63;
    gNEcam = 1;
    return;
  }
}

/* Comprueba la base candidata: el ID de varios dispositivos leido por MMCONFIG debe coincidir con el leido por PciIo. */
static int EcamValid(void) {
  int cmp = 0;
  for (UINTN i = 0; i < gNDev && cmp < 6; i++) {
    PCIDEV *d = &gDev[i];
    UINT64 a = EcamAddr(d, 0);
    if (!a) continue;
    UINT32 viaIo = R32(d, 0);                    /* gEcamOn == 0 aqui: va por PciIo */
    if (viaIo == 0xFFFFFFFFu) continue;
    if (MmR(a) != viaIo) return 0;
    cmp++;
  }
  return cmp >= 2;
}

static int ExtRead(PCIDEV *d, UINT32 off, UINT32 *v) {
  *v = 0xFFFFFFFFu;
  if (gEcamOn) { UINT64 a = EcamAddr(d, off); if (!a) return 0; *v = MmR(a); return 1; }
  return !EFI_ERROR(d->Io->Pci.Read(d->Io, 2, off, 1, v));
}

static void InitExtCfg(PCIDEV *g) {
  gEcamOn = 0;
  UINT32 h = 0xFFFFFFFFu;
  EFI_STATUS st = g->Io->Pci.Read(g->Io, 2, 0x100, 1, &h);
  if (!EFI_ERROR(st) && h != 0xFFFFFFFFu) { Log("  Configuracion extendida: PciIo la entrega (OK)."); return; }
  Log("  Configuracion extendida: PciIo no la entrega (%s). Probando MMCONFIG directo...", EFI_ERROR(st) ? "error" : "todo unos");
  gEcamSrc = "tabla ACPI MCFG";
  FindMcfg();
  if (gNEcam && !EcamValid()) { Log("  La base de MCFG (0x%X) no supera la validacion cruzada con PciIo. Descartada.", gEcam[0].base); gNEcam = 0; }
  if (!gNEcam) {
    gEcamSrc = "PCIEXBAR del chipset";
    TryPciexbar();
    if (gNEcam && !EcamValid()) { Log("  La base de PCIEXBAR (0x%X) no supera la validacion cruzada con PciIo. Descartada.", gEcam[0].base); gNEcam = 0; }
  }
  if (!gNEcam) { Log("  No encontre un MMCONFIG utilizable."); return; }
  gEcamOn = 1;
  UINT32 x = 0xFFFFFFFFu;
  if (!ExtRead(g, 0x100, &x) || x == 0xFFFFFFFFu) { gEcamOn = 0; Log("  MMCONFIG (0x%X) no entrega datos de la GPU. Descartado.", gEcam[0].base); return; }
  Log("  Usando MMCONFIG en 0x%X (%s), validado contra PciIo.", gEcam[0].base, gEcamSrc);
}

/* Ventana MMIO de 64 bits que el host bridge puede repartir (segun RootBridgeIo->Configuration) */
typedef struct { UINT64 lo, hi; } APER;
static APER gAper[4]; static int gNAper;
static void GetAperture(PCIDEV *g) {
  gNAper = 0;
  EFI_HANDLE *hs = 0; UINTN n = 0;
  if (EFI_ERROR(gBS->LocateHandleBuffer(2, &gRbIoGuid, 0, &n, &hs)) || !hs) { Log("  Ventana MMIO del host bridge: no disponible (sin RootBridgeIo)."); return; }
  for (UINTN i = 0; i < n; i++) {
    void *p = 0;
    if (EFI_ERROR(gBS->HandleProtocol(hs[i], &gRbIoGuid, &p)) || !p) continue;
    EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *rb = (EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *)p;
    if ((UINTN)rb->SegmentNumber != g->Seg || !rb->Configuration) continue;
    void *res = 0;
    if (EFI_ERROR(rb->Configuration(rb, &res)) || !res) continue;
    const UINT8 *d = (const UINT8 *)res;
    for (int k = 0; k < 64 && d[0] != 0x79; k++) {
      UINTN tl = (d[0] & 0x80) ? 3 + ((UINTN)d[1] | ((UINTN)d[2] << 8)) : 1 + (UINTN)(d[0] & 7);
      if (d[0] == 0x8A && tl >= 46 && d[3] == 0) {                   /* QWORD, tipo memoria */
        UINT64 mn = Rd64(d + 14), mx = Rd64(d + 22);
        if (mx >= 0x100000000ULL && mx >= mn) {
          if (mn < 0x100000000ULL) mn = 0x100000000ULL;
          if (gNAper < 4) { gAper[gNAper].lo = mn; gAper[gNAper].hi = mx; gNAper++; }
        }
      }
      d += tl;
    }
  }
  gBS->FreePool(hs);
  if (!gNAper) Log("  Ventana MMIO de 64 bits del host bridge: no declarada.");
  for (int i = 0; i < gNAper; i++) Log("  Ventana MMIO de 64 bits del host bridge: 0x%X - 0x%X", gAper[i].lo, gAper[i].hi);
}

static void ScanPci(void) {
  EFI_HANDLE *hs = 0; UINTN n = 0;
  gNDev = 0; gIncomplete = 0;
  if (EFI_ERROR(gBS->LocateHandleBuffer(2, &gPciIoGuid, 0, &n, &hs)) || !hs) { Log("No se encontraron dispositivos PCI (PciIo)."); return; }
  for (UINTN i = 0; i < n && gNDev < sizeof gDev / sizeof gDev[0]; i++) {
    PCIDEV *d = &gDev[gNDev];
    void *io = 0;
    if (EFI_ERROR(gBS->HandleProtocol(hs[i], &gPciIoGuid, &io)) || !io) {gIncomplete=1;continue;}
    d->H = hs[i]; d->Io = (EFI_PCI_IO_PROTOCOL *)io;
    if (EFI_ERROR(d->Io->GetLocation(d->Io, &d->Seg, &d->Bus, &d->Dev, &d->Func))) {gIncomplete=1;continue;}
    UINT32 id = R32(d, 0), cl = R32(d, 8), hd = R32(d, 0x0C);
    d->Ven = (UINT16)(id & 0xFFFF); d->Did = (UINT16)(id >> 16);
    d->Class = (UINT8)(cl >> 24); d->Sub = (UINT8)(cl >> 16); d->Hdr = (UINT8)((hd >> 16) & 0x7F);
    gNDev++;
  }
  if (n > sizeof gDev / sizeof gDev[0]) { gIncomplete = 1; Log("Aviso: hay mas dispositivos PCI (%u) de los que ReBarLab inventaria.", U(n)); }
  gBS->FreePool(hs);
}

static void DumpDevices(void) {
  Log("--- Dispositivos PCI (%u) ---", U(gNDev));
  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *d = &gDev[i];
    Log("%02X:%02X.%X %04X:%04X clase %02X:%02X tipo %u", U(d->Bus), U(d->Dev), U(d->Func), U(d->Ven), U(d->Did), U(d->Class), U(d->Sub), U(d->Hdr));
    if (d->Hdr == 1) {
      UINT32 b = R32(d, 0x18), w = R32(d, 0x24);
      UINT64 wb = ((UINT64)(w & 0xFFF0) << 16) | ((UINT64)R32(d, 0x28) << 32);
      UINT64 wl = ((UINT64)((w >> 16) & 0xFFF0) << 16) | ((UINT64)R32(d, 0x2C) << 32) | 0xFFFFF;
      Log("    puente: bus %u..%u ventana prefetchable %s0x%X-0x%X", U(b >> 8 & 0xFF), U(b >> 16 & 0xFF), (wb > wl) ? "(apagada) " : "", wb, wl);
    }
    int nb = (d->Hdr == 0) ? 6 : (d->Hdr == 1 ? 2 : 0);
    for (int k = 0; k < nb; k++) {
      UINT64 base, len; int im, pf, wd;
      if (GetBarInfo(d, k, &base, &len, &im, &pf, &wd))
        Log("    PciIo-BAR%u %s%s%s base 0x%X tamanio 0x%X", U(k), im ? "mem" : "io", pf ? " pref" : "", wd ? " 64b" : "", base, len);
    }
  }
}

/* ------------------------------------------------------------------ */
/* Resizable BAR                                                         */
/* ------------------------------------------------------------------ */
static int gExtFail;   /* 1 = PciIo no dejo leer la configuracion extendida (resultado no concluyente) */
static UINT32 FindExtCap(PCIDEV *d, UINT32 id) {
  UINT32 off = 0x100;
  gExtFail = 0;
  for (int i = 0; i < 64 && off >= 0x100 && off < 0x1000; i++) {
    UINT32 h = 0xFFFFFFFFu;
    if (!ExtRead(d, off, &h)) { gExtFail = 1; return 0; }
    /* un encabezado valido nunca es todo unos: significa que la lectura no llego al dispositivo */
    if (h == 0xFFFFFFFFu) { if (off == 0x100) gExtFail = 1; return 0; }
    if (h == 0) return 0;
    if ((h & 0xFFFF) == id) return off;
    off = (h >> 20) & 0xFFF;
    if (off & 3) return 0;
  }
  return 0;
}

static void FmtSize(char *b, UINTN cap, int code) {
  int s = 20 + code; UINT64 v; const char *u;
  if (s >= 40)      { v = 1ULL << (s - 40); u = "TB"; }
  else if (s >= 30) { v = 1ULL << (s - 30); u = "GB"; }
  else              { v = 1ULL << (s - 20); u = "MB"; }
  Fmt(b, cap, "%u %s", v, u);
}

typedef struct { UINT64 lo, hi; char what[28]; } RANGE;
#define MAXR 1024
static RANGE gOther[MAXR];
static int gNOther;

static int Overlap(UINT64 al, UINT64 ah, UINT64 bl, UINT64 bh) { return !(ah < bl || bh < al); }
static UINT64 AlignUp(UINT64 v, UINT64 a) { return (v + a - 1) & ~(a - 1); }
static UINT64 AlignDown(UINT64 v, UINT64 a) { return v & ~(a - 1); }
static int PhysBits(void) {
  UINT32 a = 0x80000000u, b = 0, c = 0, d = 0;
  __asm__ volatile("cpuid" : "+a"(a), "+b"(b), "+c"(c), "+d"(d));
  if (a < 0x80000008u) return 36;
  a = 0x80000008u; b = c = d = 0;
  __asm__ volatile("cpuid" : "+a"(a), "+b"(b), "+c"(c), "+d"(d));
  int bits = (int)(a & 0xFF);
  return (bits >= 32 && bits <= 52) ? bits : 36;
}
static int IsAncestor(PCIDEV *br, PCIDEV *g) {
  if (br->Hdr != 1 || br->Seg != g->Seg) return 0;
  UINT32 b = R32(br, 0x18);
  UINTN sec = (b >> 8) & 0xFF, sub = (b >> 16) & 0xFF;
  return sec != 0 && g->Bus >= sec && g->Bus <= sub;
}
static void DecodeWin(UINT32 r24, UINT32 r28, UINT32 r2C, UINT64 *wb, UINT64 *wl) {
  *wb = ((UINT64)(r24 & 0xFFF0) << 16) | ((UINT64)r28 << 32);
  *wl = ((UINT64)((r24 >> 16) & 0xFFF0) << 16) | ((UINT64)r2C << 32) | 0xFFFFF;
}

typedef struct { PCIDEV *br; UINT32 o24, o28, o2C, n24, n28, n2C; } WIN;
typedef struct { int bar; UINT32 oldlo, oldhi; UINT64 oldaddr, newaddr, size; int wide; } MOVE;
typedef struct {
  int T, Told, reloc; UINT32 ctrlOff; UINT32 b0lo, b0hi; UINT64 S, b0, nb0;
  MOVE mv[6]; int nmv; WIN win[4]; int nwin;
} PLAN;

/* RAM y similares por encima de 4 GB segun el mapa de memoria de UEFI (tipos 1-7, 9, 10, 13, 14).
   Se ignoran Reserved(0), Unusable(8) y MMIO(11, 12) para no dar falsos conflictos con rangos de dispositivos. */
static int gMemMapOk;
static UINT64 gRamTop;                            /* ultimo byte de RAM por encima de 4 GB (0 si no hay) */
static void AddMemMap(void) {
  gMemMapOk = 0; gRamTop = 0;
  UINTN sz = 0, key = 0, ds = 0; UINT32 dv = 0;
  EFI_STATUS st = gBS->GetMemoryMap(&sz, 0, &key, &ds, &dv);
  if (st != EFI_BUFFER_TOO_SMALL || ds < 40 || ds > 512) return;
  sz += ds * 16;                                  /* margen: AllocatePool puede anadir descriptores */
  UINT8 *buf = 0;
  if (EFI_ERROR(gBS->AllocatePool(4, sz, (void **)&buf)) || !buf) return;
  UINTN got = sz;
  st = gBS->GetMemoryMap(&got, buf, &key, &ds, &dv);
  if (!EFI_ERROR(st) && ds >= 40 && ds<=512 && got<=sz && got%ds==0) {
    gMemMapOk = 1;
    UINT64 hi = 0; int n = 0;
    for (UINTN o = 0; o + 40 <= got; o += ds) {
      UINT32 t = (UINT32)buf[o] | ((UINT32)buf[o + 1] << 8) | ((UINT32)buf[o + 2] << 16) | ((UINT32)buf[o + 3] << 24);
      UINT64 start = Rd64(buf + o + 8), pages = Rd64(buf + o + 24);
      if (!pages) continue;
      if(pages-1 > ((~0ULL-start)>>12) || (start & 4095)) {gIncomplete=1;break;}
      if (t==0 || t==8 || t==11 || t==12) {
        if(Overlap(start,start+pages*4096-1,0x2000000000ULL,0x22001fffffULL)){
          Log("H110: UEFI descriptor type %u overlaps target.",U(t));gIncomplete=1;
        }
        continue;
      }
      UINT64 end = start + pages * 4096 - 1;
      if (end < 0x100000000ULL) continue;
      if (start < 0x100000000ULL) start = 0x100000000ULL;
      if (gNOther >= MAXR) { gIncomplete = 1; break; }
      RANGE *r = &gOther[gNOther++]; r->lo = start; r->hi = end;
      Fmt(r->what, sizeof r->what, "memoria (tipo %u)", U(t));
      if (end > hi) hi = end;
      n++;
    }
    gRamTop = hi;
    Log("  Mapa de memoria de UEFI: %u regiones de RAM sobre 4 GB%s0x%X", U(n), n ? ", la ultima termina en " : ".", n ? hi : 0);
  }
  gBS->FreePool(buf);
}

/* Rangos ocupados por todo lo que NO es la GPU objetivo ni sus puentes superiores */
static void BuildOthers(PCIDEV *g) {
  gNOther = 0;
  AddMemMap();
  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *d = &gDev[i];
    if (d == g) continue;
    int nb = (d->Hdr == 0) ? 6 : (d->Hdr == 1 ? 2 : 0);
    for (int k = 0; k < nb; k++) {
      UINT64 base, len; int im, pf, wd;
      if (GetBarInfo(d, k, &base, &len, &im, &pf, &wd) && im) {
        if (gNOther >= MAXR) { gIncomplete = 1; break; }
        RANGE *r = &gOther[gNOther++]; r->lo = base; r->hi = base + len - 1;
        Fmt(r->what, sizeof r->what, "%02X:%02X.%X BAR%u", U(d->Bus), U(d->Dev), U(d->Func), U(k));
      }
    }
    if (d->Hdr == 1 && !IsAncestor(d, g)) {
      UINT32 a = R32(d, 0x24), b = R32(d, 0x28), c = R32(d, 0x2C);
      if ((a & 0xF) != 1) b = c = 0;              /* sin ventana de 64 bits: las mitades altas no valen */
      UINT64 wb, wl; DecodeWin(a, b, c, &wb, &wl);
      if (wb <= wl) {
        if (gNOther >= MAXR) { gIncomplete = 1; continue; }
        RANGE *r = &gOther[gNOther++]; r->lo = wb; r->hi = wl;
        Fmt(r->what, sizeof r->what, "puente %02X:%02X.%X", U(d->Bus), U(d->Dev), U(d->Func));
      }
    }
  }
}
/* 1 si [lo,hi] empieza justo donde empieza algun BAR/ventana y termina justo donde termina otro */
static int EdgeMatch(UINT64 lo, UINT64 hi) {
  int s = 0, e = 0;
  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *d = &gDev[i];
    int nb = (d->Hdr == 0) ? 6 : (d->Hdr == 1 ? 2 : 0);
    for (int k = 0; k < nb; k++) {
      UINT64 base, len; int im, pf, wd;
      if (GetBarInfo(d, k, &base, &len, &im, &pf, &wd) && im && len) {
        if (base == lo) s = 1;
        if (base + len - 1 == hi) e = 1;
      }
    }
    if (d->Hdr == 1) {
      UINT32 a = R32(d, 0x24), b = R32(d, 0x28), c = R32(d, 0x2C);
      if ((a & 0xF) != 1) b = c = 0;
      UINT64 wb, wl; DecodeWin(a, b, c, &wb, &wl);
      if (wb <= wl) { if (wb == lo) s = 1; if (wl == hi) e = 1; }
    }
  }
  return s && e;
}

/* Algunos firmwares (AMI Aptio IV) devuelven en Configuration solo lo YA ASIGNADO: una caja ajustada alrededor de los BAR
   existentes, no el limite del host bridge. En esas placas el ACPI (_CRS del bus raiz, lo unico que Windows acepta) declara
   la ventana de 64 bits desde el final de la RAM hasta el final de lo asignado por la BIOS (medido en una H61: 0x41F000000 -
   0x81EFFFFFF con RAM hasta 0x41EFFFFFF y ultimo BAR en 0x81EF05FFF). Poner un BAR fuera de ella deja al dispositivo con
   "no hay recursos suficientes" (Codigo 12). Por eso aqui NO se sube hasta el limite fisico de la CPU: solo se baja el
   inicio hasta el final de la RAM. Los conflictos con otros dispositivos y con la RAM se siguen comprobando aparte. */


static const char *Conflict(UINT64 lo, UINT64 hi) {
  for (int i = 0; i < gNOther; i++) if (Overlap(lo, hi, gOther[i].lo, gOther[i].hi)) return gOther[i].what;
  return 0;
}

typedef struct { int reg, wide, pref; UINT32 lo, hi; UINT64 base, size; } GBAR;

/* BAR de memoria de la GPU distintos de BAR0 (se identifican por registro; el tamano, por direccion) */
static int ReadGpuBars(PCIDEV *g, GBAR *out) {
  int n = 0;
  for (int k = 2; k < 6; k++) {
    UINT32 l = R32(g, 0x10 + 4 * (UINT32)k);
    if (l == 0 || l == 0xFFFFFFFFu || (l & 1)) continue;
    int wide = (((l >> 1) & 3) == 2), pref = (int)((l >> 3) & 1);
    UINT32 h = wide ? R32(g, 0x10 + 4 * (UINT32)(k + 1)) : 0;
    UINT64 base = ((UINT64)h << 32) | (l & ~0xFu);
    int reg = k;
    if (wide) k++;
    if (base == 0) continue;
    UINT64 sz = 0;
    if (!BarLenByBase(g, base, &sz)) { Log("  BAR del registro 0x%X (base 0x%X): no pude leer su tamanio. Abortado.", U(0x10 + 4 * reg), base); return -1; }
    out[n].reg = reg; out[n].wide = wide; out[n].pref = pref; out[n].lo = l; out[n].hi = h; out[n].base = base; out[n].size = sz; n++;
  }
  return n;
}

static int InAperture(UINT64 lo, UINT64 hi) {
  if (gNAper == 0) return 1;                      /* sin datos del host bridge: no se puede comprobar */
  for (int i = 0; i < gNAper; i++) if (lo >= gAper[i].lo && hi <= gAper[i].hi) return 1;
  return 0;
}

/* Un intento de plan para el tamano T. reloc=0: BAR0 crece en su sitio. reloc=1: BAR0 y los BAR prefetchable
   de la GPU se reubican juntos en un hueco libre de la ventana MMIO. info=1: solo informativo (no se ejecutara). */
static int TryPlan(PCIDEV *g, UINT32 ctrlOff, int Told, int T, int reloc, int info, PLAN *pl) {
  UINT8 *z = (UINT8 *)pl; for (UINTN i = 0; i < sizeof *pl; i++) z[i] = 0;
  pl->ctrlOff = ctrlOff; pl->Told = Told; pl->T = T; pl->reloc = reloc; pl->S = 1ULL << (20 + T);
  UINT64 S = pl->S;
  char ts[24]; FmtSize(ts, sizeof ts, T);
  Log("  --- Intento: BAR0 -> %s, %s%s ---", ts, reloc ? "reubicando BAR0 en un hueco libre" : "en su sitio", info ? " (solo informativo)" : "");

  UINT32 lo = R32(g, 0x10), hi = R32(g, 0x14);
  if (lo & 1) { Log("  BAR0 es de E/S. Abortado."); return 0; }
  if (((lo >> 1) & 3) != 2) { Log("  BAR0 no es de 64 bits. Abortado."); return 0; }
  UINT64 b0 = ((UINT64)hi << 32) | (lo & ~0xFu);
  if (b0 == 0) { Log("  BAR0 sin direccion asignada. Abortado."); return 0; }
  if (!reloc || b0!=0xe0000000ULL || Told!=8 || T!=13) return 0;
  pl->b0 = b0; pl->b0lo = lo; pl->b0hi = hi;

  GBAR gb[4]; int ng = ReadGpuBars(g, gb);
  if (ng < 0) return 0;

  int bits = PhysBits();
  UINT64 maxaddr = (bits >= 63) ? ~0ULL : (1ULL << bits);
  Log("  La CPU direcciona %u bits (hasta 0x%X).", U(bits), maxaddr - 1);

  UINT64 nb0 = b0, prLo, prHi;
  struct { UINT64 lo, hi; } keep[6]; int nkeep = 0;

  if (!reloc) {
    if (b0 & (S - 1)) {
      if (!gCfg.allowmove) { Log("  BAR0 en 0x%X no esta alineada a %s. Abortado (allowmove=1 la movera, pero rompe el framebuffer de la GOP).", b0, ts); return 0; }
      nb0 = AlignUp(b0, S);
      MOVE *m = &pl->mv[pl->nmv++]; m->bar = 0; m->oldlo = lo; m->oldhi = hi; m->oldaddr = b0; m->newaddr = nb0; m->size = S; m->wide = 1;
    }
    UINT64 r0lo = nb0, r0hi = nb0 + S - 1, cursor = r0hi + 1;
    prLo = r0lo; prHi = r0hi;
    for (int i = 0; i < ng; i++) {
      GBAR *b = &gb[i];
      if (Overlap(b->base, b->base + b->size - 1, r0lo, r0hi)) {
        if (!b->pref) { Log("  BAR%u no es prefetchable y quedaria pisado por BAR0: no puedo moverlo con seguridad. Abortado.", U(b->reg)); return 0; }
        if (pl->nmv >= 6) { Log("  Demasiados BAR a mover. Abortado."); return 0; }
        UINT64 na = AlignUp(cursor, b->size);
        MOVE *m = &pl->mv[pl->nmv++];
        m->bar = b->reg; m->oldlo = b->lo; m->oldhi = b->hi; m->oldaddr = b->base; m->newaddr = na; m->size = b->size; m->wide = b->wide;
        Log("  BAR%u (0x%X, %u KB) quedaria pisado por BAR0: se movera a 0x%X", U(b->reg), b->base, U(b->size >> 10), na);
        if (!b->wide && na >= 0x100000000ULL) { Log("  BAR%u es de 32 bits y no puede ir sobre 4 GB. Abortado.", U(b->reg)); return 0; }
        cursor = na + b->size;
        if (b->pref) { if (na < prLo) prLo = na; if (na + b->size - 1 > prHi) prHi = na + b->size - 1; }
      } else {
        keep[nkeep].lo = b->base; keep[nkeep].hi = b->base + b->size - 1; nkeep++;
        if (b->pref && b->base >= 0x100000000ULL) { if (b->base < prLo) prLo = b->base; if (b->base + b->size - 1 > prHi) prHi = b->base + b->size - 1; }
      }
    }
    for (int i = 0; i < pl->nmv; i++)
      for (int j = 0; j < nkeep; j++)
        if (Overlap(pl->mv[i].newaddr, pl->mv[i].newaddr + pl->mv[i].size - 1, keep[j].lo, keep[j].hi)) { Log("  Un BAR movido pisaria otro BAR de la GPU. Abortado."); return 0; }
  } else {
    if (gNAper == 0) { Log("  No conozco la ventana MMIO de 64 bits del host bridge: no puedo buscar un hueco. Abortado."); return 0; }
    for (int i = 0; i < ng; i++) if (gb[i].pref && !gb[i].wide) { Log("  BAR%u es prefetchable de 32 bits: no se puede reubicar sobre 4 GB. Abortado.", U(gb[i].reg)); return 0; }
    UINT64 pos[4] = {0, 0, 0, 0}; UINT64 base = 0, wlo = 0, whi = 0; int found = 0;
    UINT64 ref = AlignDown(b0, S);                 /* la caja de tamano S que contiene al BAR0 actual */
    UINT64 oldEnd = b0 + (1ULL << (20 + Told)) - 1;
    /* Candidatos alineados a S, de los mas cercanos al BAR0 actual a los mas lejanos (a igual distancia, primero el de abajo).
       Los BAR vecinos de la GPU van pegados justo debajo de BAR0 (asi la ventana del puente queda lo mas dentro posible de
       lo que el ACPI declara); si eso no cabe, se prueban encima. */
    for (UINT64 it = 0; it < 4096 && !found; it++) {
      for (int dir = 0; dir < 2 && !found; dir++) {
        UINT64 cand;
        if (dir == 0) { if (it * S > ref) continue; cand = ref - it * S; }
        else { if (it == 0) continue; cand = ref + it * S; if (cand < ref) continue; }
        if (cand < 0x100000000ULL) continue;
        for (int lay = 0; lay < 2 && !found; lay++) {
          UINT64 cur, ps[4] = {0, 0, 0, 0}, wl, wh; int ok = 1;
          if (lay == 0) {
            cur = cand;
            for (int i = 0; i < ng && ok; i++) if (gb[i].pref) {
              if (cur < gb[i].size) { ok = 0; break; }
              ps[i] = AlignDown(cur - gb[i].size, gb[i].size); cur = ps[i];
            }
            wl = cur; wh = cand + S - 1;
          } else {
            cur = cand + S;
            for (int i = 0; i < ng; i++) if (gb[i].pref) { ps[i] = AlignUp(cur, gb[i].size); cur = ps[i] + gb[i].size; }
            wl = cand; wh = cur - 1;
          }
          if (!ok) continue;
          wl &= ~0xFFFFFULL; wh |= 0xFFFFFULL;            /* las ventanas de los puentes son de 1 MB */
          if (wh >= maxaddr || !InAperture(wl, wh)) continue;
          int bad = Overlap(wl, wh, b0, oldEnd);
          for (int i = 0; i < ng && !bad; i++) if (gb[i].pref && Overlap(wl, wh, gb[i].base, gb[i].base + gb[i].size - 1)) bad = 1;
          if (bad || Conflict(wl, wh)) continue;
          base = cand; wlo = wl; whi = wh; found = 1;
          for (int i = 0; i < ng; i++) pos[i] = ps[i];
        }
      }
    }
    if (!found) { Log("  No hay un hueco libre de %s (mas los BAR vecinos) dentro de la ventana MMIO del host bridge. Abortado.", ts); return 0; }
    Log("  Hueco libre encontrado: 0x%X - 0x%X", wlo, whi);
    nb0 = base; prLo = wlo; prHi = whi;
    MOVE *m0 = &pl->mv[pl->nmv++]; m0->bar = 0; m0->oldlo = lo; m0->oldhi = hi; m0->oldaddr = b0; m0->newaddr = base; m0->size = S; m0->wide = 1;
    Log("  BAR0 (0x%X) se movera a 0x%X", b0, base);
    for (int i = 0; i < ng; i++) {
      if (!gb[i].pref) continue;
      if (pl->nmv >= 6) { Log("  Demasiados BAR a mover. Abortado."); return 0; }
      MOVE *m = &pl->mv[pl->nmv++];
      m->bar = gb[i].reg; m->oldlo = gb[i].lo; m->oldhi = gb[i].hi; m->oldaddr = gb[i].base; m->newaddr = pos[i]; m->size = gb[i].size; m->wide = gb[i].wide;
      Log("  BAR%u (0x%X, %u KB) se movera a 0x%X", U(gb[i].reg), gb[i].base, U(gb[i].size >> 10), pos[i]);
    }
  }
  pl->nb0 = nb0;

  if (prHi >= maxaddr) { Log("  El rango nuevo (hasta 0x%X) excede lo que direcciona la CPU. Abortado.", prHi); return 0; }
  if (!InAperture(prLo, prHi)) { Log("  El rango 0x%X-0x%X queda fuera de la ventana MMIO de 64 bits del host bridge. Abortado.", prLo, prHi); return 0; }

  const char *c = Conflict(nb0, nb0 + S - 1);
  if (c) { Log("  CONFLICTO: BAR0 nuevo 0x%X-0x%X pisa a %s. Abortado.", nb0, nb0 + S - 1, c); return 0; }
  for (int i = 0; i < pl->nmv; i++) {
    c = Conflict(pl->mv[i].newaddr, pl->mv[i].newaddr + pl->mv[i].size - 1);
    if (c) { Log("  CONFLICTO: BAR%u nuevo pisa a %s. Abortado.", U(pl->mv[i].bar), c); return 0; }
  }

  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *br = &gDev[i];
    if (!IsAncestor(br, g)) continue;
    if (pl->nwin >= 4) { Log("  Demasiados puentes superiores. Abortado."); return 0; }
    WIN *w = &pl->win[pl->nwin++];
    w->br = br; w->o24 = R32(br, 0x24); w->o28 = R32(br, 0x28); w->o2C = R32(br, 0x2C);
    if ((w->o24 & 0xF) != 1) { Log("  El puente %02X:%02X.%X no tiene ventana prefetchable de 64 bits. Abortado.", U(br->Bus), U(br->Dev), U(br->Func)); return 0; }
    UINT64 wb, wl; DecodeWin(w->o24, w->o28, w->o2C, &wb, &wl);
    UINT64 nb = reloc ? prLo : ((wb <= wl && wb < prLo) ? wb : prLo);
    UINT64 nl = reloc ? prHi : ((wb <= wl && wl > prHi) ? wl : prHi);
    nb &= ~0xFFFFFULL; nl |= 0xFFFFFULL;
    w->n24 = (w->o24 & 0x000F000Fu) | (UINT32)((nb >> 16) & 0xFFF0) | ((UINT32)((nl >> 16) & 0xFFF0) << 16);
    w->n28 = (UINT32)(nb >> 32); w->n2C = (UINT32)(nl >> 32);
    Log("  Puente %02X:%02X.%X ventana prefetchable %s0x%X-0x%X  ->  0x%X-0x%X", U(br->Bus), U(br->Dev), U(br->Func), (wb > wl) ? "(apagada) " : "", wb, wl, nb, nl);
    c = Conflict(nb, nl);
    if (c) { Log("  CONFLICTO: la ventana ampliada pisa a %s. Abortado.", c); return 0; }
  }
  if (pl->nwin == 0) Log("  (La GPU no cuelga de ningun puente: no hay ventanas que ajustar.)");
  if (info) Log("  Plan informativo: BAR0 -> %s en 0x%X. Seria viable con allowmove=1.", ts, nb0);
  else Log("  Plan: BAR0 %s base 0x%X (%s); movimientos: %u; ventanas a ajustar: %u. VIABLE.", reloc ? "reubicada en la" : "conserva", nb0, ts, U(pl->nmv), U(pl->nwin));
  return 1;
}

static int gAltT; static UINT64 gAltBase;   /* plan con reubicacion que seria viable pero no esta permitido */

static int BuildPlan(PCIDEV *g, UINT32 cap, PLAN *pl) {
  gAltT = 0; gAltBase = 0;
  UINT32 ctrl0 = R32(g, cap + 8);
  int n = (int)((ctrl0 >> 5) & 7);
  if (n < 1 || n > 6) { Log("  ReBAR: numero de entradas invalido (%u). Abortado.", U(n)); return 0; }
  int found = -1, Told = 0; UINT32 mask = 0, ctrlOff = 0;
  for (int i = 0; i < n; i++) {
    UINT32 capr = R32(g, cap + 4 + 8 * (UINT32)i), ctrl = R32(g, cap + 8 + 8 * (UINT32)i);
    int bar = (int)(ctrl & 7), code = (int)((ctrl >> 8) & 0x1F);
    UINT32 m = capr >> 4;
    char cur[24], list[160]; UINTN l = 0; list[0] = 0;
    FmtSize(cur, sizeof cur, code);
    for (int k = 0; k < 20; k++) if ((m >> k) & 1) { char s[24]; FmtSize(s, sizeof s, k); Fmt(list + l, sizeof list - l, "%s ", s); while (list[l]) l++; }
    Log("  ReBAR entrada %u: BAR%u tamanio actual %s (codigo %u) | soportados: %s", U(i), U(bar), cur, U(code), list);
    if (bar == 0 && found < 0) { found = i; mask = m; Told = code; ctrlOff = cap + 8 + 8 * (UINT32)i; }
  }
  if (found < 0) { Log("  No hay entrada ReBAR para BAR0. Abortado."); return 0; }
  if (gIncomplete) { Log("  El inventario de dispositivos o de memoria quedo recortado: no puedo garantizar que no haya conflictos. Abortado."); return 0; }
  if (!gMemMapOk) { Log("  No pude leer el mapa de memoria de UEFI: no puedo descartar que el rango pise RAM. Abortado."); return 0; }

  int want = gCfg.size, maxs = gCfg.maxsize;
  if (maxs < 0) maxs = 0;
  if (maxs > 30) maxs = 30;
  if (want > maxs) want = maxs;
  if (want < 0) want = 0;
  char ws[24]; FmtSize(ws, sizeof ws, want);
  if (want <= Told) { Log("  El BAR0 ya tiene ese tamanio o mayor (actual: codigo %u; pedido: %s). Nada que hacer.", U(Told), ws); return 0; }
  Log("  Pedido: hasta %s (tope maxsize=%u).", ws, U(maxs));

  int tried = 0;
  for (int T = want; T > Told; T--) {
    if (!((mask >> T) & 1)) continue;
    tried++;

    if (gCfg.allowmove) { if (TryPlan(g, ctrlOff, Told, T, 1, 0, pl)) return 1; }
    else if (!gAltT) { PLAN alt; if (TryPlan(g, ctrlOff, Told, T, 1, 1, &alt)) { gAltT = T; gAltBase = alt.nb0; } }
  }
  if (!tried) Log("  Ningun tamanio soportado entre el actual y %s. Abortado.", ws);
  return 0;
}

/* Cambia la ventana prefetchable de un puente sin pasar por estados mezclados:
   primero se invalida (base > limite), luego las mitades altas y al final la baja. */
static void SetWin(PCIDEV *br, UINT32 r24, UINT32 r28, UINT32 r2C) {
  W32(br, 0x24, (r24 & 0x000F000Fu) | 0x0000FFF0u);
  /* Close the upper limit before lowering the base during rollback. */
  W32(br, 0x2C, 0);
  W32(br, 0x28, r28);
  W32(br, 0x2C, r2C);
  W32(br, 0x24, r24);
}

/* Deshace todo. El tamanio ReBAR va PRIMERO: fija que bits de cada BAR son de solo lectura. */
static void Restore(PCIDEV *g, PLAN *pl, UINT32 oldctrl, UINT16 cmd) {
  W32(g, pl->ctrlOff, oldctrl);
  W32(g, 0x10, pl->b0lo); W32(g, 0x14, pl->b0hi);      /* BAR0 como estaba, aunque el dispositivo la haya tocado */
  for (int i = 0; i < pl->nmv; i++) {
    MOVE *m = &pl->mv[i];
    W32(g, 0x10 + 4 * (UINT32)m->bar, m->oldlo);
    if (m->wide) W32(g, 0x14 + 4 * (UINT32)m->bar, m->oldhi);
  }
  for (int i = 0; i < pl->nwin; i++) { WIN *w = &pl->win[i]; SetWin(w->br, w->o24, w->o28, w->o2C); }
  W16(g, 4, cmd);
}

static int ExecuteInner(PCIDEV *g, PLAN *pl, UINT16 cmd) {
  UINT32 oldctrl = R32(g, pl->ctrlOff);
  W16(g, 4, (UINT16)(cmd & ~7u));
  if (R16(g, 4) & 7) { Log("  La GPU no apago su decodificacion. Abortado sin cambios."); W16(g, 4, cmd); return 0; }

  Log("  [2/6] ampliando ventanas de los puentes superiores");
  for (int i = 0; i < pl->nwin; i++) { WIN *w = &pl->win[i]; SetWin(w->br, w->n24, w->n28, w->n2C); }
  int ok = 1;
  for (int i = 0; i < pl->nwin; i++) {
    WIN *w = &pl->win[i];
    UINT32 a = R32(w->br, 0x24), b = R32(w->br, 0x28), c = R32(w->br, 0x2C);
    if (a != w->n24 || b != w->n28 || c != w->n2C) {
      Log("    Puente %02X:%02X.%X: leido %X %X %X, esperado %X %X %X", U(w->br->Bus), U(w->br->Dev), U(w->br->Func), U(a), U(b), U(c), U(w->n24), U(w->n28), U(w->n2C));
      ok = 0;
    }
  }
  if (!ok) { Log("  Una ventana no quedo como se pidio. Revirtiendo."); Restore(g, pl, oldctrl, cmd); return 0; }

  Log("  [3/6] escribiendo el tamanio ReBAR (codigo %u)", U(pl->T));
  W32(g, pl->ctrlOff, (oldctrl & ~0x1F00u) | ((UINT32)pl->T << 8));
  UINT32 chk = R32(g, pl->ctrlOff);
  if ((int)((chk >> 8) & 0x1F) != pl->T) {
    Log("  La GPU no acepto el tamanio (leido codigo %u). Revirtiendo.", U((chk >> 8) & 0x1F));
    Restore(g, pl, oldctrl, cmd);
    return 0;
  }

  Log("  [4/6] reubicando BAR que quedaban pisados (%u)", U(pl->nmv));
  for (int i = 0; i < pl->nmv; i++) {
    MOVE *m = &pl->mv[i];
    W32(g, 0x10 + 4 * (UINT32)m->bar, (m->oldlo & 0xFu) | ((UINT32)m->newaddr & 0xFFFFFFF0u));
    if (m->wide) W32(g, 0x14 + 4 * (UINT32)m->bar, (UINT32)(m->newaddr >> 32));
  }

  Log("  [5/6] verificando registros");
  for (int i = 0; i < pl->nmv; i++) {
    MOVE *m = &pl->mv[i];
    UINT32 l = R32(g, 0x10 + 4 * (UINT32)m->bar), h = m->wide ? R32(g, 0x14 + 4 * (UINT32)m->bar) : 0;
    UINT64 now = ((UINT64)h << 32) | (l & ~0xFu);
    Log("    BAR%u ahora en 0x%X (esperado 0x%X)", U(m->bar), now, m->newaddr);
    if (now != m->newaddr) ok = 0;
  }
  UINT32 lo = R32(g, 0x10), hi = R32(g, 0x14);
  UINT64 nb0 = ((UINT64)hi << 32) | (lo & ~0xFu);
  Log("    BAR0 en 0x%X (esperado 0x%X), ReBAR codigo %u", nb0, pl->nb0, U((R32(g, pl->ctrlOff) >> 8) & 0x1F));
  if (nb0 != pl->nb0) ok = 0;
  if (!ok) { Log("  Verificacion fallida. Revirtiendo."); Restore(g, pl, oldctrl, cmd); return 0; }

  Log("  [6/6] reactivando la GPU (comando 0x%X)", U(cmd));
  W16(g, 4, cmd);
  if ((R16(g, 4) & 7) != (cmd & 7)) Log("  Aviso: el comando de la GPU quedo en 0x%X (se esperaba 0x%X).", U(R16(g, 4)), U(cmd));
  return 1;
}


/* H110-PLUS profile. The address range is based on the Windows host bridge
   resource (128..192 GiB), not a guess from the top of RAM. Windows may
   redistribute empty port windows when it boots. Never edit those ports. */
#define BASE8G 0x2000000000ULL
#define END8G  0x22001FFFFFULL
#define READY "H110-P8 PROBE READY 8192"
static UINT64 *fbPtr;
static UINT64 fbWas;
static PLAN saved;
static UINT32 savedCtrl;
static UINT16 savedCmd;
static PCIDEV *changed;

static int TakeRequest(void) {
  EFI_FILE_PROTOCOL *f=0;
  static char history[49152];
  char key[32], expected[]="H110-RX580-8192-ONCE";
  UINTN n=sizeof key;
  if (!gRoot || gRoot->Open(gRoot,&f,(CHAR16*)u"H1108.ON",FILE_READ|FILE_WRITE,0)!=0 || !f) return 0;
  if(f->Read(f,&n,key)!=0 || n!=sizeof(expected)-1) { f->Close(f); return 0; }
  for(UINTN i=0;i<n;i++) if(key[i]!=expected[i]) { f->Close(f); return 0; }
  if(f->Delete(f)!=0) return 0;
  f=0;
  if(gRoot->Open(gRoot,&f,(CHAR16*)u"H1108.ON",FILE_READ,0)!=EFI_NOT_FOUND){if(f)f->Close(f); return 0;}
  n=sizeof history;
  if(gRoot->Open(gRoot,&f,(CHAR16*)u"rebar.log",FILE_READ,0)!=0 || !f) return 0;
  EFI_STATUS st=f->Read(f,&n,history); f->Close(f);
  if(st || n>=sizeof history) return 0;
  for(UINTN i=0;i+sizeof(READY)<=n;i++){
    UINTN j=0; while(j<sizeof(READY)-1 && history[i+j]==READY[j]) j++;
    if(j==sizeof(READY)-1 && history[i+j]=='\n') return 1;
  }
  Log("H110: previous successful probe required.");
  return 0;
}
static int CheckGop(void){
  EFI_HANDLE *hs=0; UINTN n=0;
  fbPtr=0;
  if(gBS->LocateHandleBuffer(2,&gGopGuid,0,&n,&hs)!=0 || !hs) return 0;
  int ok=1;
  for(UINTN i=0;i<n;i++){
    void *p=0;
    if(gBS->HandleProtocol(hs[i],&gGopGuid,&p)!=0 || !p){ok=0;break;}
    UINT8 *mode=*(UINT8**)((UINT8*)p+24);
    if(!mode){ok=0;break;}
    UINT64 *fb=(UINT64*)(mode+24);
    Log("H110 GOP base 0x%X length 0x%X",fb[0],fb[1]);
    if(*fb<0xe0000000ULL || *fb>=0xf0000000ULL || !fb[1] ||
       fb[1]>0xf0000000ULL-*fb || (fbPtr && fbPtr!=fb)){ok=0;break;}
    fbPtr=fb; fbWas=*fb;
  }
  gBS->FreePool(hs);
  return ok && fbPtr;
}
static int Profile(PCIDEV *g) {
  if(gNDev!=17 || gIncomplete) {Log("H110: inventory count=%u incomplete=%u",U(gNDev),U(gIncomplete));return 0;}
  Log("H110 GPU registers: command=%X BAR0=%X:%X BAR2=%X:%X BAR5=%X",U(R16(g,4)),U(R32(g,0x14)),U(R32(g,0x10)),U(R32(g,0x1c)),U(R32(g,0x18)),U(R32(g,0x24)));
  int host=0,peg=0,audio=0,h110=0,ports=0;
  if(g->Seg || g->Bus!=1 || g->Dev || g->Func || g->Ven!=0x1002 || g->Did!=0x67df ||
     R32(g,0x10)!=0xe000000c || R32(g,0x14) || R32(g,0x18)!=0xf000000c ||
     R32(g,0x1c) || R32(g,0x24)!=0xf7e00000 || (R16(g,4)&2)==0 || R16(g,4)==0xffff) return 0;
  UINT64 len=0;
  if(!BarLenByBase(g,0xe0000000,&len) || len!=0x10000000) return 0;
  for(UINTN i=0;i<gNDev;i++){
    PCIDEV *d=&gDev[i];
    Log("H110 checking %02X:%02X.%X",U(d->Bus),U(d->Dev),U(d->Func));
    if(d->Seg || d->Ven==0xffff || d->Did==0xffff || d->Hdr>1) return 0;
    if(d!=g && d->Hdr==0){
      for(UINT32 off=0x10;off<=0x24;off+=4){
        UINT32 v=R32(d,off);
        if(v==0xffffffffu) return 0;
        if(!v || (v&1)) continue;
        UINT64 addr=v&~15u;
        if((v&6)==4){
          if(off==0x24) return 0;
          off+=4;
          addr|=(UINT64)R32(d,off)<<32;
        }
        if(addr>=0x100000000ULL && (addr<0x2ffff00000ULL || addr>0x2ffff25fffULL)) return 0;
      }
    }
    if(d->Bus==1 && d!=g){
      if(d->Dev || d->Func!=1 || d->Ven!=0x1002 || d->Did!=0xaaf0) return 0;
      audio++;
    }
    if(d->Bus==0 && d->Ven==0x8086 && d->Func==0){
      if(d->Dev==0 && d->Did==0x591f) host++;
      if(d->Dev==31 && d->Did==0xa143) h110++;
      if(d->Dev==1 && d->Did==0x1901 && d->Hdr==1 &&
         (R32(d,0x18)&0xffffff)==0x010100 && R32(d,0x24)==0xf011e001 &&
         !R32(d,0x28) && !R32(d,0x2c)) peg++;
      if((d->Dev==28 && d->Did==0xa114) || (d->Dev==29 && d->Did==0xa118)){
        UINT32 buses=R32(d,0x18);
        UINTN first=(buses>>8)&255, last=(buses>>16)&255;
        if((buses&255) || first<=1 || first>last || last==255) return 0;
        for(UINTN k=0;k<gNDev;k++){
          if(gDev[k].Seg==d->Seg && gDev[k].Bus>=first && gDev[k].Bus<=last){
            Log("H110: %04X has a device on bus %u",U(d->Did),U(gDev[k].Bus));return 0;
          }
        }
        UINT64 lo,hi;
        DecodeWin(R32(d,0x24),R32(d,0x28),R32(d,0x2c),&lo,&hi);
        if(lo<=hi || d->Hdr!=1) return 0;
        ports++;
      }
    }
  }
  Log("H110 host=%u PEG=%u audio=%u LPC=%u idle ports=%u",U(host),U(peg),U(audio),U(h110),U(ports));
  return host==1 && peg==1 && audio==1 && h110==1 && ports==2;
}
static int Restored(PCIDEV *g) {
  WIN *w=&saved.win[0];
  return R16(g,4)==savedCmd && R32(g,saved.ctrlOff)==savedCtrl &&
    R32(g,0x10)==saved.b0lo && !R32(g,0x14) && R32(g,0x18)==saved.mv[1].oldlo &&
    !R32(g,0x1c) && R32(w->br,0x24)==w->o24 && !R32(w->br,0x28) && !R32(w->br,0x2c);
}
static int uncertain;
static void Undo(void){
  if(!changed) return;
  gWriteEnabled=1;
  W16(changed,4,savedCmd & ~7u);
  if(!(R16(changed,4)&7)) Restore(changed,&saved,savedCtrl,savedCmd);
  gWriteEnabled=0;
  if(Restored(changed)){*fbPtr=fbWas; Log("H110: original registers restored.");}
  else {uncertain=1; Log("H110: rollback unverified. Power off and remove USB.");}
  changed=0;
}
static int HandleGpu(PCIDEV *g){
  if(!Profile(g)){Log("H110 STOP: PCI profile mismatch.");return 0;}
  InitExtCfg(g);
  UINT32 cap=FindExtCap(g,0x15);
  if(cap!=0x200 || (gEcamOn && EcamAddr(g,0x208)!=0xf8100208ULL)){
    Log("H110 STOP: unexpected ReBAR capability or ECAM.");return 0;}
  GetAperture(g); BuildOthers(g);
  Log("H110 map=%u incomplete=%u RAM top=0x%X",U(gMemMapOk),U(gIncomplete),gRamTop);
  if(gNAper!=1 || gAper[0].lo!=0x2ffff00000ULL || gAper[0].hi!=0x2ffff25fffULL ||
     !EdgeMatch(gAper[0].lo,gAper[0].hi) || !gMemMapOk || gIncomplete ||
     !gRamTop || gRamTop>=BASE8G || Conflict(BASE8G,END8G)){
    Log("H110 STOP: resource map changed, incomplete or in conflict.");return 0;}
  gAper[0].lo=BASE8G; gAper[0].hi=END8G;
  Log("H110: fixed candidate 0x%X-0x%X. Windows must rebalance idle port reservations.",BASE8G,END8G);
  if(R32(g,cap+4)==0xffffffffu || !(R32(g,cap+4)&(1u<<17))){Log("H110 STOP: 8 GiB unsupported.");return 0;}
  if(!CheckGop()){Log("H110 STOP: GOP mismatch.");return 0;}
  PLAN pl;
  if(!BuildPlan(g,cap,&pl) || !pl.reloc || pl.nwin!=1 || pl.nmv!=2 || pl.Told!=8 ||
     pl.T!=13 || pl.ctrlOff!=0x208 || pl.b0!=0xe0000000 || pl.nb0!=BASE8G ||
     pl.mv[1].bar!=2 || pl.mv[1].size!=0x200000 || pl.mv[1].newaddr!=BASE8G+0x200000000ULL ||
     pl.win[0].br->Did!=0x1901 || pl.win[0].n28!=0x20 || pl.win[0].n2C!=0x22 ||
     pl.win[0].n24!=0x00110001){Log("H110 STOP: plan rejected.");return 0;}
  if(!gCfg.apply){Log(READY);Log("No PCI writes. Windows compatibility untested.");return 0;}
  saved=pl; savedCtrl=R32(g,pl.ctrlOff); savedCmd=R16(g,4);
  if(!Restored(g) || (savedCtrl&0x1f07)!=0x800 || savedCmd==0xffff || !(savedCmd&2) ||
    !fbPtr || *fbPtr!=fbWas) return 0;
  Log("H110: one-shot 8 GiB. If stalled, power off and remove USB.");
  FlushLog();
  gQuiet=1; gWriteEnabled=1;
  int ok=ExecuteInner(g,&pl,savedCmd);
  gWriteEnabled=0;
  if(!ok){
    uncertain=!Restored(g);
    Log(uncertain?"H110: rollback unverified. Power off.":"H110: failed, rollback verified.");
    return 0;
  }
  changed=g;
  if(R16(g,4)!=savedCmd || R32(g,pl.ctrlOff)!=((savedCtrl&~0x1f00u)|0xd00u)){
    Undo();return 0;}
  *fbPtr=BASE8G+(fbWas-pl.b0);
  Log("H110 APPLIED 8 GiB. Verify in Windows.");
  return 1;
}
typedef struct { UINT8 Type, SubType, Length[2]; } DP;
static int Chainload(void) {
  EFI_HANDLE *hs = 0; UINTN n = 0;
  if (EFI_ERROR(gBS->LocateHandleBuffer(2, &gSfsGuid, 0, &n, &hs)) || !hs) { Log("No hay sistemas de archivos para buscar Windows."); return 0; }
  CHAR16 *path = (CHAR16 *)u"\\EFI\\Microsoft\\Boot\\bootmgfw.efi";
  UINTN plen = 0; while (path[plen]) plen++;
  for (UINTN i = 0; i < n; i++) {
    if (hs[i] == gOurDevice) continue;
    void *s = 0;
    if (EFI_ERROR(gBS->HandleProtocol(hs[i], &gSfsGuid, &s)) || !s) continue;
    EFI_FILE_PROTOCOL *root = 0, *f = 0;
    if (EFI_ERROR(((EFI_SFS *)s)->OpenVolume((EFI_SFS *)s, &root)) || !root) continue;
    EFI_STATUS st = root->Open(root, &f, path, FILE_READ, 0);
    if (!EFI_ERROR(st) && f) f->Close(f);
    root->Close(root);
    if (EFI_ERROR(st)) continue;

    void *dpv = 0;
    if (EFI_ERROR(gBS->HandleProtocol(hs[i], &gDevPathGuid, &dpv)) || !dpv) continue;
    DP *p = (DP *)dpv; UINTN len = 0;
    while (!(p->Type == 0x7F && p->SubType == 0xFF)) {
      UINTN l = (UINTN)p->Length[0] | ((UINTN)p->Length[1] << 8);
      if (l < 4 || len > 4096) break;
      len += l; p = (DP *)((UINT8 *)p + l);
    }
    UINTN fl = 4 + (plen + 1) * 2, total = len + fl + 4;
    UINT8 *buf = 0;
    if (EFI_ERROR(gBS->AllocatePool(4, total, (void **)&buf)) || !buf) continue;
    for (UINTN k = 0; k < len; k++) buf[k] = ((UINT8 *)dpv)[k];
    buf[len] = 4; buf[len + 1] = 4; buf[len + 2] = (UINT8)(fl & 0xFF); buf[len + 3] = (UINT8)(fl >> 8);
    for (UINTN k = 0; k <= plen; k++) { buf[len + 4 + 2 * k] = (UINT8)(path[k] & 0xFF); buf[len + 5 + 2 * k] = (UINT8)(path[k] >> 8); }
    buf[total - 4] = 0x7F; buf[total - 3] = 0xFF; buf[total - 2] = 4; buf[total - 1] = 0;

    Log("Arrancando Windows Boot Manager...");
    FlushLog();
    EFI_HANDLE img = 0;
    st = gBS->LoadImage(0, gImage, buf, 0, 0, &img);
    if (EFI_ERROR(st) || !img) { Log("LoadImage fallo (0x%X).", U(st)); FlushLog(); gBS->FreePool(buf); continue; }
    st = gBS->StartImage(img, 0, 0);
    Log("El Boot Manager devolvio el control (0x%X).", U(st));
    FlushLog();
    gBS->FreePool(buf);
    gBS->FreePool(hs);
    return 1;
  }
  Log("No encontre \\EFI\\Microsoft\\Boot\\bootmgfw.efi en otros volumenes.");
  gBS->FreePool(hs);
  return 0;
}

/* ------------------------------------------------------------------ */
EFI_STATUS EFIAPI efi_main(EFI_HANDLE image, EFI_SYSTEM_TABLE *st) {
  gST = st; gBS = st->BootServices; gImage = image;
  gBS->SetWatchdogTimer(0, 0, 0, 0);
  void *li = 0;
  if (!EFI_ERROR(gBS->HandleProtocol(image, &gLoadedImageGuid, &li)) && li) {
    gOurDevice = ((EFI_LOADED_IMAGE_PROTOCOL *)li)->DeviceHandle;
    void *sfs = 0;
    if (!EFI_ERROR(gBS->HandleProtocol(gOurDevice, &gSfsGuid, &sfs)) && sfs) ((EFI_SFS *)sfs)->OpenVolume((EFI_SFS *)sfs, &gRoot);
  }
  Log("ReBarLab 1.3 / H110 P8 - experimental, no BIOS flash");
  gCfg=(CFG){TakeRequest(),13,13,1,6,1,0x1002};
  Log("H110-PLUS P8 / RX 580 / 8 GiB");
  Log("Config: modo=%s size=%u maxsize=%u chain=%u pause=%u allowmove=%u vendor=0x%X",
      gCfg.apply ? "apply" : "probe", U(gCfg.size), U(gCfg.maxsize), U(gCfg.chain), U(gCfg.pause), U(gCfg.allowmove), U(gCfg.vendor));
  ScanPci();
  DumpDevices();
  int handled = 0;
  for (UINTN i = 0; i < gNDev; i++) {
    PCIDEV *d = &gDev[i];
    if (d->Class == 0x03 && (gCfg.vendor == 0 || d->Ven == gCfg.vendor)) { handled++; HandleGpu(d); break; }   /* tras modificar una GPU, la cache de PciBus ya no vale para otra */
  }
  if (!handled) Log("No se encontro ninguna GPU (clase 03) del fabricante 0x%X.", U(gCfg.vendor));
  FlushLog();
  if (gCfg.pause < 0) gCfg.pause = 0;
  if (gCfg.pause > 120) gCfg.pause = 120;
  if(!changed) Pause(gCfg.pause);
  if (gCfg.chain && !uncertain) Chainload();
  if(changed) { Undo(); FlushLog(); }
  return EFI_SUCCESS;
}
