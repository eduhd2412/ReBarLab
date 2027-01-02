/*
 * Banco de pruebas de ReBarLab: firmware UEFI simulado (PCI, ReBAR, sistema de archivos).
 * Compila h110.c con HOST_TEST para Windows x64.
 */
#define HOST_TEST 1
#include "../src/h110.c"
typedef void FILE;
extern FILE *fopen(const char*,const char*);
extern int fclose(FILE*),fflush(FILE*),fputs(const char*,FILE*),_unlink(const char*),_snprintf(char*,size_t,const char*,...),printf(const char*,...);
extern size_t fread(void*,size_t,size_t,FILE*),fwrite(const void*,size_t,size_t,FILE*);
extern void *memcpy(void*,const void*,size_t),*memset(void*,int,size_t),*malloc(size_t),*calloc(size_t,size_t);
extern void free(void*);
extern char *strcpy(char*,const char*),*strstr(const char*,const char*),*getenv(const char*);
extern int memcmp(const void*,const void*,size_t);
#define snprintf _snprintf
#define unlink _unlink

/* ---------------------------------------------------------------- */
/* Dispositivo PCI simulado                                          */
/* ---------------------------------------------------------------- */
typedef struct {
  EFI_PCI_IO_PROTOCOL io;           /* DEBE ser el primer miembro */
  UINT8 cfg[4096];
  int bus, dev, func;
  UINT64 cbase[6], clen[6]; int cmem[6], cpref[6], cwide[6];   /* cache del PciBus */
  UINT32 rebar_off; UINT32 rebar_mask; int reject_rebar;       /* ReBAR simulada */
  UINT64 fixed_len[6];              /* tamanio fisico por BAR (BAR0 depende de ReBAR) */
  int ext_fail, ext_ones;           /* lectura >=0x100: error / todo unos */
  int ro_win;                       /* el puente ignora escrituras a 0x24/0x28/0x2C */
  int bar0_scramble;                /* BAR0 se descoloca al aceptar un tamanio ReBAR */
  int bar2_stuck;                   /* BAR2 ignora escrituras */
} MDev;

typedef struct { int dev; UINT32 off; UINT32 val; int width; UINT16 cmd; } Ev;
static Ev gEv[512]; static int gNEv;
static int gViolations;                 /* escrituras mal alineadas, etc. */
static int gCtrlWriteWithDecodeOn;      /* ReBAR escrita con decodificacion activa */
static MDev gM[24]; static int gNM;
static EFI_HANDLE gMainDevs[24];
static int gLogicalBars;      /* 1 = numeracion de BAR del PciBus de AMI (un BAR de 64 bits cuenta como uno) */
static UINT64 gEcamBase = 0xF8000000ULL;

static UINT32 *c32(MDev *d, UINT32 off) { return (UINT32 *)(d->cfg + off); }
static UINT16 *c16(MDev *d, UINT32 off) { return (UINT16 *)(d->cfg + off); }

static UINT64 bar0_len(MDev *d) {
  if (!d->rebar_off) return d->fixed_len[0];
  return 1ULL << (20 + ((*c32(d, d->rebar_off + 8) >> 8) & 0x1F));
}

static EFI_STATUS EFIAPI m_read(EFI_PCI_IO_PROTOCOL *This, UINT32 W, UINT32 Off, UINTN Cnt, void *Buf) {
  MDev *d = (MDev *)This; size_t w = (size_t)1 << W;
  if (Off + w * Cnt > 4096) return EFI_INVALID_PARAMETER;
  if (Off >= 0x100) { if (d->ext_fail) return EFI_UNSUPPORTED; if (d->ext_ones) { memset(Buf, 0xFF, w * Cnt); return 0; } }
  memcpy(Buf, d->cfg + Off, w * Cnt); return 0;
}
static EFI_STATUS EFIAPI m_write(EFI_PCI_IO_PROTOCOL *This, UINT32 W, UINT32 Off, UINTN Cnt, void *Buf) {
  MDev *d = (MDev *)This; size_t w = (size_t)1 << W;
  if (Off + w * Cnt > 4096 || Cnt != 1) return EFI_INVALID_PARAMETER;
  UINT32 v = 0; memcpy(&v, Buf, w);
  if (gNEv < 512) { gEv[gNEv].dev = (int)(d - gM); gEv[gNEv].off = Off; gEv[gNEv].val = v; gEv[gNEv].width = (int)w; gEv[gNEv].cmd = *c16(d, 4); gNEv++; }
  if (d->ro_win && (Off == 0x24 || Off == 0x28 || Off == 0x2C)) return 0;
  if (d->bar2_stuck && (Off == 0x18 || Off == 0x1C)) return 0;
  if (d->rebar_off && Off == d->rebar_off + 8 && W == 2) {
    if (*c16(d, 4) & 2) gCtrlWriteWithDecodeOn++;
    int code = (int)((v >> 8) & 0x1F);
    if (!d->reject_rebar && ((d->rebar_mask >> code) & 1)) { *c32(d, Off) = v; if (d->bar0_scramble) *c32(d, 0x10) = (*c32(d, 0x10) & 0xFu) | 0x40000000u; }
    return 0;
  }
  /* BAR de endpoint: comprobar alineacion al tamanio */
  if (d->cfg[0x0E] == 0 && Off >= 0x10 && Off < 0x28 && W == 2) {
    int idx = (int)((Off - 0x10) / 4);
    UINT64 len = (idx == 0) ? bar0_len(d) : d->fixed_len[idx];
    if (len && (v & 0xF0000000u) != 0 && !(v & 1)) { /* BAR de memoria con direccion baja */
      if ((UINT64)(v & ~0xFu) & (len - 1) & 0xFFFFFFFFu) gViolations++;
    }
  }
  memcpy(d->cfg + Off, &v, w);
  return 0;
}
static EFI_STATUS EFIAPI m_loc(EFI_PCI_IO_PROTOCOL *This, UINTN *S, UINTN *B, UINTN *D, UINTN *F) {
  MDev *d = (MDev *)This; *S = 0; *B = (UINTN)d->bus; *D = (UINTN)d->dev; *F = (UINTN)d->func; return 0;
}
static void wr64(UINT8 *p, UINT64 v) { for (int i = 0; i < 8; i++) p[i] = (UINT8)(v >> (8 * i)); }
static EFI_STATUS EFIAPI m_getbar(EFI_PCI_IO_PROTOCOL *This, UINT8 idx, UINT64 *sup, void **res) {
  MDev *d = (MDev *)This; int r = -1;
  if (gLogicalBars) { int c = 0; for (int i = 0; i < 6; i++) if (d->clen[i]) { if (c == idx) { r = i; break; } c++; } }
  else if (idx <= 5 && d->clen[idx]) r = idx;
  if (r < 0) return EFI_UNSUPPORTED;
  UINT8 *b = calloc(1, 48);
  b[0] = 0x8A; b[1] = 0x2B; b[3] = d->cmem[r] ? 0 : 1; b[5] = d->cpref[r] ? 0x06 : 0;
  wr64(b + 6, d->cwide[r] ? 64 : 32); wr64(b + 14, d->cbase[r]); wr64(b + 22, d->cbase[r] + d->clen[r] - 1); wr64(b + 38, d->clen[r]);
  b[46] = 0x79; *sup = 0; *res = b; return 0;
}

static MDev *new_dev(int bus, int dev, int func, UINT16 ven, UINT16 did, UINT8 cls, UINT8 sub, UINT8 hdr) {
  MDev *d = &gM[gNM++]; memset(d, 0, sizeof *d);
  d->io.Pci.Read = m_read; d->io.Pci.Write = m_write; d->io.GetLocation = m_loc; d->io.GetBarAttributes = m_getbar;
  d->bus = bus; d->dev = dev; d->func = func;
  *c32(d, 0) = (UINT32)ven | ((UINT32)did << 16);
  *c32(d, 8) = ((UINT32)cls << 24) | ((UINT32)sub << 16);
  *c32(d, 0x0C) = (UINT32)hdr << 16;
  return d;
}
static void bar64(MDev *d, int i, UINT64 base, UINT64 len, int pref) {
  *c32(d, 0x10 + 4 * (UINT32)i) = ((UINT32)base & 0xFFFFFFF0u) | 4 | (pref ? 8 : 0);
  *c32(d, 0x14 + 4 * (UINT32)i) = (UINT32)(base >> 32);
  d->cbase[i] = base; d->clen[i] = len; d->cmem[i] = 1; d->cpref[i] = pref; d->cwide[i] = 1; d->fixed_len[i] = len;
}
static void bar32(MDev *d, int i, UINT64 base, UINT64 len) {
  *c32(d, 0x10 + 4 * (UINT32)i) = (UINT32)base;
  d->cbase[i] = base; d->clen[i] = len; d->cmem[i] = 1; d->fixed_len[i] = len;
}
static void bario(MDev *d, int i, UINT64 port, UINT64 len) {
  *c32(d, 0x10 + 4 * (UINT32)i) = (UINT32)port | 1;
  d->cbase[i] = port; d->clen[i] = len; d->cmem[i] = 0; d->fixed_len[i] = len;
}
static void setwin(MDev *br, UINT64 base, UINT64 limit_inclusive) {
  *c32(br, 0x24) = 1 | (UINT32)((base >> 16) & 0xFFF0) | ((1u | (UINT32)((limit_inclusive >> 16) & 0xFFF0)) << 16);
  *c32(br, 0x28) = (UINT32)(base >> 32); *c32(br, 0x2C) = (UINT32)(limit_inclusive >> 32);
}
static void setwin_off(MDev *br) { *c32(br, 0x24) = 0x0001FFF1; *c32(br, 0x28) = 0; *c32(br, 0x2C) = 0; }
static void setbus(MDev *br, int pri, int sec, int sub) { *c32(br, 0x18) = (UINT32)pri | ((UINT32)sec << 8) | ((UINT32)sub << 16); }

/* Topologia del PC del usuario (segun su informe) */
static struct { MDev *gpu, *rp, *aud; } T;
static void build_topology(void) {
  gNM = 0; gNEv = 0; gViolations = 0; gCtrlWriteWithDecodeOn = 0;
  memset(gM, 0, sizeof gM);
  new_dev(0, 0, 0, 0x8086, 0x0150, 0x06, 0x00, 0);
  MDev *rp = new_dev(0, 1, 0, 0x8086, 0x0151, 0x06, 0x04, 1);
  setbus(rp, 0, 1, 1); setwin(rp, 0x800000000ULL, 0x8101FFFFFULL);
  MDev *gpu = new_dev(1, 0, 0, 0x1002, 0x67DF, 0x03, 0x00, 0);
  bar64(gpu, 0, 0x800000000ULL, 0x10000000ULL, 1);
  bar64(gpu, 2, 0x810000000ULL, 0x200000ULL, 1);
  bario(gpu, 4, 0xE000, 0x100);
  bar32(gpu, 5, 0xF7E00000ULL, 0x40000ULL);
  gpu->rebar_off = 0x200; gpu->rebar_mask = 0x3F000u >> 4;   /* 256MB..8GB => codigos 8..13 */
  *c32(gpu, 0x100) = 0x0001 | (1u << 16) | (0x200u << 20);    /* AER -> siguiente 0x200 */
  *c32(gpu, 0x200) = 0x0015 | (1u << 16);
  *c32(gpu, 0x204) = 0x3F000u;
  *c32(gpu, 0x208) = (1u << 5) | (8u << 8);                   /* 1 entrada, BAR0, 256 MB */
  *c16(gpu, 4) = 0x0007;
  MDev *aud = new_dev(1, 0, 1, 0x1002, 0xAAF0, 0x04, 0x03, 0);
  bar32(aud, 0, 0xF7E40000ULL, 0x4000ULL);
  MDev *ehci = new_dev(0, 0x1A, 0, 0x8086, 0x1C2D, 0x0C, 0x03, 0); bar32(ehci, 0, 0xF7F01000ULL, 0x400);
  MDev *sata = new_dev(0, 0x1F, 2, 0x8086, 0x1C02, 0x01, 0x06, 0); bar32(sata, 5, 0xF7F00000ULL, 0x800);
  MDev *rp2 = new_dev(0, 0x1C, 0, 0x8086, 0x1C10, 0x06, 0x04, 1); setbus(rp2, 0, 2, 2); setwin_off(rp2);
  MDev *nic = new_dev(2, 0, 0, 0x10EC, 0x8168, 0x02, 0x00, 0); bario(nic, 0, 0xD000, 0x100); bar64(nic, 2, 0xF7D04000ULL, 0x1000, 1); bar64(nic, 4, 0xF7D00000ULL, 0x4000, 1);
  (void)ehci; (void)sata; (void)rp2; (void)nic;
  T.gpu = gpu; T.rp = rp; T.aud = aud;
  for (int i = 0; i < gNM; i++) gMainDevs[i] = &gM[i];
}

/* ---------------------------------------------------------------- */
/* Sistema de archivos simulado                                      */
/* ---------------------------------------------------------------- */
typedef struct MFile { EFI_FILE_PROTOCOL p; FILE *fp; char path[600]; char hostdir[512]; } MFile;
typedef struct { EFI_SFS sfs; char dir[512]; UINT8 dpath[64]; } MFs;
static MFs gFs[2];          /* 0 = USB (nuestro), 1 = ESP de Windows */
static char gTmp[512];
static void a16(const CHAR16 *s, char *o) { for (; *s; s++, o++) *o = (*s == '\\') ? '/' : (char)*s; *o = 0; }
static EFI_STATUS EFIAPI f_close(EFI_FILE_PROTOCOL *t) { MFile *f = (MFile *)t; if (f->fp) fclose(f->fp); free(f); return 0; }
static EFI_STATUS EFIAPI f_del(EFI_FILE_PROTOCOL *t) { MFile *f = (MFile *)t; if (f->fp) fclose(f->fp); unlink(f->path); free(f); return 0; }
static EFI_STATUS EFIAPI f_read(EFI_FILE_PROTOCOL *t, UINTN *n, void *b) { MFile *f = (MFile *)t; *n = fread(b, 1, *n, f->fp); return 0; }
static EFI_STATUS EFIAPI f_write(EFI_FILE_PROTOCOL *t, UINTN *n, void *b) { MFile *f = (MFile *)t; *n = fwrite(b, 1, *n, f->fp); fflush(f->fp); return 0; }
static EFI_STATUS EFIAPI f_open(EFI_FILE_PROTOCOL *t, EFI_FILE_PROTOCOL **nw, CHAR16 *name, UINT64 mode, UINT64 attr) {
  MFile *r = (MFile *)t; char rel[400]; a16(name, rel);
  MFile *f = calloc(1, sizeof *f); strcpy(f->hostdir, r->hostdir);
  snprintf(f->path, sizeof f->path, "%s/%s", r->hostdir, rel[0] == '/' ? rel + 1 : rel);
  const char *m = (mode & FILE_WRITE) ? "r+b" : "rb";
  f->fp = fopen(f->path, m);
  if (!f->fp && (mode & FILE_CREATE)) f->fp = fopen(f->path, "w+b");
  if (!f->fp) { free(f); return EFI_NOT_FOUND; }
  f->p.Close = f_close; f->p.Delete = f_del; f->p.Read = f_read; f->p.Write = f_write; f->p.Open = f_open;
  *nw = &f->p; return 0;
}
static EFI_STATUS EFIAPI s_open(EFI_SFS *s, EFI_FILE_PROTOCOL **root) {
  MFs *fs = (MFs *)s; MFile *f = calloc(1, sizeof *f);
  strcpy(f->hostdir, fs->dir); f->p.Open = f_open; f->p.Close = f_close; f->p.Delete = f_del; f->p.Read = f_read; f->p.Write = f_write;
  *root = &f->p; return 0;
}

/* ---------------------------------------------------------------- */
/* Servicios de arranque simulados                                   */
/* ---------------------------------------------------------------- */
typedef struct { int kind; void *obj; } MH;      /* 1=pci 2=imagen 3=fs */
static MH gH[48]; static int gNH;
static MH *gRbHandle, *gGopHandle;
static EFI_LOADED_IMAGE_PROTOCOL gLI;
static int gStarted, gLoaded; static UINT8 gLoadedDp[256]; static UINTN gLoadedDpLen;
static int gStallCalls;
static EFI_HANDLE gImgH;

static int geq(EFI_GUID *a, EFI_GUID *b) { return memcmp(a, b, sizeof *a) == 0; }
static EFI_STATUS EFIAPI b_alloc(UINT32 t, UINTN s, void **b) { *b = malloc(s); return *b ? 0 : EFIERR(9); }
static EFI_STATUS EFIAPI b_free(void *b) { free(b); return 0; }
static EFI_STATUS EFIAPI b_handle(EFI_HANDLE h, EFI_GUID *g, void **i) {
  MH *m = (MH *)h; if (!m) return EFI_INVALID_PARAMETER;
  if (m->kind == 1 && geq(g, &gPciIoGuid)) { *i = m->obj; return 0; }
  if (m->kind == 2 && geq(g, &gLoadedImageGuid)) { *i = &gLI; return 0; }
  if (m->kind == 3 && geq(g, &gSfsGuid)) { *i = &((MFs *)m->obj)->sfs; return 0; }
  if (m->kind == 3 && geq(g, &gDevPathGuid)) { *i = ((MFs *)m->obj)->dpath; return 0; }
  if (m->kind == 4 && geq(g, &gRbIoGuid)) { *i = m->obj; return 0; }
  if (m->kind == 5 && geq(g, &gGopGuid)) { *i = m->obj; return 0; }
  return EFI_UNSUPPORTED;
}
static EFI_STATUS EFIAPI b_locbuf(UINT32 st, EFI_GUID *g, void *k, UINTN *n, EFI_HANDLE **buf) {
  int kind = geq(g, &gPciIoGuid) ? 1 : (geq(g, &gSfsGuid) ? 3 : (geq(g, &gRbIoGuid) ? 4 : (geq(g, &gGopGuid) ? 5 : 0)));
  EFI_HANDLE *a = calloc(48, sizeof *a); UINTN c = 0;
  for (int i = 0; i < gNH; i++) if (gH[i].kind == kind) a[c++] = &gH[i];
  if (!c) { free(a); return EFI_NOT_FOUND; }
  *n = c; *buf = a; return 0;
}
static EFI_STATUS EFIAPI b_stall(UINTN us) { gStallCalls++; return 0; }
static EFI_STATUS EFIAPI b_wd(UINTN a, UINT64 b, UINTN c, CHAR16 *d) { return 0; }
static EFI_STATUS EFIAPI b_load(BOOLEAN bp, EFI_HANDLE par, void *dp, void *src, UINTN ss, EFI_HANDLE *img) {
  UINTN len = 0; DP *p = dp;
  while (1) { UINTN l = p->Length[0] | ((UINTN)p->Length[1] << 8); len += l; if (p->Type == 0x7F && p->SubType == 0xFF) break; p = (DP *)((UINT8 *)p + l); }
  memcpy(gLoadedDp, dp, len); gLoadedDpLen = len; gLoaded++; *img = &gImgH; return 0;
}
static int atBoot;
static EFI_STATUS EFIAPI b_start(EFI_HANDLE i, UINTN *s, CHAR16 **d) { gStarted++; atBoot=(changed && fbPtr && *fbPtr==BASE8G && *c32(T.gpu,0x14)==32 && *c32(T.gpu,0x1c)==34 && *c32(T.gpu,0x18)==12 && *c32(T.gpu,0x10)==12 && *c32(T.rp,0x28)==32 && *c32(T.rp,0x2c)==34 && *c32(T.rp,0x24)==0x00110001 && *c32(T.gpu,0x208)==0xd20); return 0; }
static EFI_SYSTEM_TABLE gSTm;
/* RootBridgeIo simulado: devuelve descriptores ACPI QWORD con bus, E/S, MMIO32 y MMIO64 */
static UINT64 gAperLo = 0x800000000ULL, gAperHi = 0xFFFFFFFFFULL, gAperLo2 = 0, gAperHi2 = 0;
static UINT8 gRbRes[512];
static UINT8 *qw(UINT8 *p, UINT8 type, UINT8 spec, UINT64 gran, UINT64 mn, UINT64 mx) {
  p[0] = 0x8A; p[1] = 0x2B; p[2] = 0; p[3] = type; p[5] = spec;
  wr64(p + 6, gran); wr64(p + 14, mn); wr64(p + 22, mx); wr64(p + 30, 0); wr64(p + 38, mx - mn + 1); return p + 46;
}
static EFI_STATUS EFIAPI rb_config(EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL *t, void **res) {
  UINT8 *p = gRbRes; memset(gRbRes, 0, sizeof gRbRes);
  p = qw(p, 2, 0, 0, 0, 255); p = qw(p, 1, 0, 16, 0x1000, 0xFFFF);
  p = qw(p, 0, 0, 32, 0xE0000000ULL, 0xFEBFFFFFULL); p = qw(p, 0, 0, 64, gAperLo, gAperHi); if (gAperHi2) p = qw(p, 0, 0, 64, gAperLo2, gAperHi2);
  p[0] = 0x79; p[1] = 0; *res = gRbRes; return 0;
}
static EFI_PCI_ROOT_BRIDGE_IO_PROTOCOL gRbM;
typedef struct { UINT32 MaxMode, Mode; void *Info; UINT64 SizeOfInfo, FrameBufferBase, FrameBufferSize; } MGopMode;
typedef struct { void *q, *s, *b; MGopMode *Mode; } MGop;
static MGop gGopM; static MGopMode gGopMode;

/* ACPI: RSDP -> XSDT -> MCFG, y los accesos MMCONFIG (ECAM) simulados */
static UINT8 gRsdp[40], gXsdt[64], gMcfg[64]; static EFI_CONFIGURATION_TABLE gCT[2];
static UINT64 gMcfgReported;
static void build_acpi(void) {
  memset(gRsdp, 0, sizeof gRsdp); memset(gXsdt, 0, sizeof gXsdt); memset(gMcfg, 0, sizeof gMcfg);
  memcpy(gMcfg, "MCFG", 4); gMcfg[4] = 60; wr64(gMcfg + 44, gMcfgReported); gMcfg[44 + 8] = 0; gMcfg[44 + 10] = 0; gMcfg[44 + 11] = 255;
  memcpy(gXsdt, "XSDT", 4); gXsdt[4] = 44; wr64(gXsdt + 36, (UINT64)(UINTN)gMcfg);
  memcpy(gRsdp, "RSD PTR ", 8); gRsdp[15] = 2; gRsdp[20] = 36; wr64(gRsdp + 24, (UINT64)(UINTN)gXsdt);
  memset(gCT, 0, sizeof gCT); gCT[0].VendorGuid = gAcpi20Guid; gCT[0].VendorTable = gRsdp;
  gSTm.NumberOfTableEntries = 1; gSTm.ConfigurationTable = gCT;
}
static MDev *ecam_dev(UINT64 a, UINT32 *off) {
  if (a < gEcamBase || a >= gEcamBase + (256ULL << 20)) return NULL;
  UINT64 x = a - gEcamBase; int bus = (int)((x >> 20) & 0xFF), dev = (int)((x >> 15) & 0x1F), fn = (int)((x >> 12) & 7); *off = (UINT32)(x & 0xFFF);
  for (int i = 0; i < gNM; i++) if (gM[i].bus == bus && gM[i].dev == dev && gM[i].func == fn) return &gM[i];
  return NULL;
}
static UINT32 mock_rd(UINT64 a) { UINT32 off; MDev *d = ecam_dev(a, &off); return d ? *c32(d, off) : 0xFFFFFFFFu; }
static void mock_wr(UINT64 a, UINT32 v) { UINT32 off; MDev *d = ecam_dev(a, &off); if (d) m_write(&d->io, 2, off, 1, &v); }

typedef struct { UINT32 type; UINT64 start, pages; } MMR;
static MMR gMM[16]; static int gNMM, gMMFail; static const UINTN gMMDs = 48;   /* paso mayor que 40 para probar el avance */
static void mm_add(UINT32 t, UINT64 start, UINT64 bytes) { gMM[gNMM].type = t; gMM[gNMM].start = start; gMM[gNMM].pages = bytes / 4096; gNMM++; }
static void default_memmap(void) {
  gNMM = 0; gMMFail = 0;
  mm_add(7, 0x0, 0x9F000);                          /* RAM baja */
  mm_add(7, 0x100000, 0xBEF00000ULL);               /* RAM hasta ~3 GB */
  mm_add(11, 0xE0000000ULL, 0x20000000ULL);         /* MMIO */
  mm_add(7, 0x100000000ULL, 0x31F000000ULL);        /* RAM sobre 4 GB: termina en 0x41EFFFFFF como en el PC real (16 GB) */
  mm_add(11, 0x800000000ULL, 0x100000000ULL);       /* MMIO sobre la GPU: NO debe contar como conflicto */
  mm_add(0, 0x840000000ULL, 0x1000000ULL);          /* Reservada sobre el destino de BAR2: se ignora a proposito */
}
static EFI_STATUS EFIAPI b_getmm(UINTN *sz, void *map, UINTN *key, UINTN *ds, UINT32 *dv) {
  if (gMMFail) return EFIERR(2);
  UINTN need = (UINTN)gNMM * gMMDs; *ds = gMMDs; *dv = 1; *key = 1;
  if (!map || *sz < need) { *sz = need; return EFI_BUFFER_TOO_SMALL; }
  memset(map, 0, need);
  for (int i = 0; i < gNMM; i++) { UINT8 *q = (UINT8 *)map + (UINTN)i * gMMDs; memcpy(q, &gMM[i].type, 4); memcpy(q + 8, &gMM[i].start, 8); memcpy(q + 24, &gMM[i].pages, 8); }
  *sz = need; return 0;
}
static char gConBuf[65536]; static int gConLen, gConWhileOff;
static EFI_STATUS EFIAPI con_out(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *t, CHAR16 *s) {
  if (T.gpu && !(*c16(T.gpu, 4) & 2)) gConWhileOff++;      /* escribio en pantalla con la GPU sin decodificar */
  for (; *s && gConLen < (int)sizeof gConBuf - 1; s++) gConBuf[gConLen++] = (char)*s;
  gConBuf[gConLen] = 0; return 0;
}

static EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL gCon = { 0, con_out };
static EFI_BOOT_SERVICES gBSm;

static void write_file(const char *path, const char *data) { FILE *f = fopen(path, "wb"); fputs(data, f); fclose(f); }
static UINT8 gDpBase[2][64];
static void setup_env(const char *cfgtext) {
  char usb[560], esp[560], cmd[1200];
  snprintf(usb, sizeof usb, "%s/usb", gTmp); snprintf(esp, sizeof esp, "%s/esp", gTmp);
  unlink("sim/usb/H1108.ON"); unlink("sim/usb/rebar.log");
  snprintf(cmd, sizeof cmd, "%s/EFI/BOOT/BOOTx64.efi", usb); write_file(cmd, "x");
  snprintf(cmd, sizeof cmd, "%s/EFI/Microsoft/Boot/bootmgfw.efi", esp); write_file(cmd, "MZ");
  if (cfgtext) { snprintf(cmd, sizeof cmd, "%s/rebar.cfg", usb); write_file(cmd, cfgtext); }

  memset(gFs, 0, sizeof gFs);
  strcpy(gFs[0].dir, usb); strcpy(gFs[1].dir, esp);
  for (int i = 0; i < 2; i++) {
    gFs[i].sfs.OpenVolume = s_open;
    UINT8 *d = gFs[i].dpath;                                   /* nodo PCI + nodo Fin */
    d[0] = 1; d[1] = 1; d[2] = 6; d[3] = 0; d[4] = (UINT8)(i + 1); d[5] = 0x1D;
    d[6] = 0x7F; d[7] = 0xFF; d[8] = 4; d[9] = 0;
  }
  build_topology();
  gNH = 0;
  for (int i = 0; i < gNM; i++) { gH[gNH].kind = 1; gH[gNH].obj = &gM[i]; gNH++; }
  gRbM.Configuration = rb_config; gRbM.SegmentNumber = 0; gRbHandle = &gH[gNH]; gH[gNH].kind = 4; gH[gNH].obj = &gRbM; gNH++;
  gGopMode.FrameBufferBase = 0x800000000ULL; gGopMode.FrameBufferSize = 0x800000; gGopM.Mode = &gGopMode; gGopHandle = &gH[gNH]; gH[gNH].kind = 5; gH[gNH].obj = &gGopM; gNH++;
  gAperLo = 0x800000000ULL; gAperHi = 0xFFFFFFFFFULL; gAperLo2 = gAperHi2 = 0; gMcfgReported = gEcamBase; build_acpi();
  gH[gNH].kind = 2; gImgH = &gH[gNH]; EFI_HANDLE imgh = &gH[gNH]; gNH++;
  gH[gNH].kind = 3; gH[gNH].obj = &gFs[0]; EFI_HANDLE usbh = &gH[gNH]; gNH++;
  gH[gNH].kind = 3; gH[gNH].obj = &gFs[1]; gNH++;
  memset(&gLI, 0, sizeof gLI); gLI.DeviceHandle = usbh;
  gBSm.AllocatePool = b_alloc; gBSm.FreePool = b_free; gBSm.HandleProtocol = b_handle; gBSm.LocateHandleBuffer = b_locbuf;
  gBSm.GetMemoryMap = b_getmm; gBSm.Stall = b_stall; gBSm.SetWatchdogTimer = b_wd; gBSm.LoadImage = b_load; gBSm.StartImage = b_start;
  gSTm.BootServices = &gBSm; gSTm.ConOut = &gCon;
  gStarted = gLoaded = 0; gLoadedDpLen = 0; gStallCalls = 0;
  default_memmap(); gConLen = 0; gConBuf[0] = 0; gConWhileOff = 0;
  /* estado global de rebarlab.c */
  gLogLen = 0; gLog[0] = 0; gRoot = 0; gWriteEnabled = 0; gNDev = 0; gNOther = 0;
  gIncomplete = 0; gQuiet = 0; changed=0; uncertain=0; gExtFail = 0; gMemMapOk = 0; gEcamOn = 0; gNEcam = 0; gNAper = 0; gAltT = 0;
  gCfg.apply = 0; gCfg.size = 10; gCfg.maxsize = 11; gCfg.chain = 1; gCfg.pause = 6; gCfg.allowmove = 0; gCfg.vendor = 0x1002;
  (void)imgh;
}
static EFI_STATUS run(void) { EFI_STATUS r = efi_main(gImgH, &gSTm); if (getenv("RB_DUMP")) { printf("----- LOG -----\n%s---------------\n", gLog); } return r; }

/* ---------------------------------------------------------------- */
static int gFail, gPass;
#define CHECK(c, ...) do { if (c) { gPass++; } else { gFail++; printf("    FALLO: "); printf(__VA_ARGS__); printf("  (linea %d)\n", __LINE__); } } while (0)
static int has(const char *s) { return strstr(gLog, s) != NULL; }
static UINT64 bar_live(MDev *d, int i) { return ((UINT64)*c32(d, 0x14 + 4 * (UINT32)i) << 32) | (*c32(d, 0x10 + 4 * (UINT32)i) & ~0xFu); }
static int rebar_code(MDev *d) { return (int)((*c32(d, d->rebar_off + 8) >> 8) & 0x1F); }
static UINT64 win_base(MDev *b) { UINT64 x, y; DecodeWin(*c32(b, 0x24), *c32(b, 0x28), *c32(b, 0x2C), &x, &y); return x; }
static UINT64 win_limit(MDev *b) { UINT64 x, y; DecodeWin(*c32(b, 0x24), *c32(b, 0x28), *c32(b, 0x2C), &x, &y); return y; }
static void fixture(int arm){
  strcpy(gTmp,"sim");setup_env("mode=apply\nallowmove=1\n");
  gMmRd=mock_rd;gMmWr=mock_wr;T.gpu->ext_fail=1;gLogicalBars=1;atBoot=0;
  gAperLo=0x2ffff00000ULL;gAperHi=0x2ffff25fffULL;
  *c32(gM,0)=0x591f8086;*c32(T.rp,0)=0x19018086;
  setwin(T.rp,0xe0000000,0xf01fffff);
  bar64(T.gpu,0,0xe0000000,0x10000000,1);bar64(T.gpu,2,0xf0000000,0x200000,1);
  gGopMode.FrameBufferBase=0xe0000000;gGopMode.FrameBufferSize=0x300000;*c16(T.gpu,4)=6;
  bar64(T.aud,0,0xf7e60000,0x4000,0);
  gM[4].dev=20; *c32(&gM[4],0)=0xa12f8086;
  bar64(&gM[4],0,0x2ffff10000ULL,0x10000,0);
  gM[5].dev=23;gM[5].func=0;*c32(&gM[5],0)=0xa1028086;
  bar32(&gM[5],0,0xf7f04000,0x2000);bar32(&gM[5],1,0xf7f07000,0x1000);
  bario(&gM[5],2,0xf050,0x10);bario(&gM[5],3,0xf040,0x10);bario(&gM[5],4,0xf020,0x20);
  bar32(&gM[5],5,0xf7f06000,0x1000);
  *c32(&gM[6],0)=0xa1148086;
  gM[7].bus=5;bario(&gM[7],0,0xd000,0x400);bar64(&gM[7],2,0xf7d04000,0x1000,0);bar64(&gM[7],4,0xf7d00000,0x4000,0);
  gMM[3].pages=0x137000000ULL/4096;
  MDev *p=new_dev(0,29,0,0x8086,0xa118,6,4,1);setbus(p,0,6,6);setwin_off(p);
  new_dev(0,31,0,0x8086,0xa143,6,1,0);
  MDev *q=new_dev(0,28,6,0x8086,0xa116,6,4,1);setbus(q,0,3,4);setwin_off(q);
  q=new_dev(0,28,7,0x8086,0xa117,6,4,1);setbus(q,0,5,5);setwin_off(q);
  q=new_dev(3,0,0,0x1b21,0x1080,6,4,1);setbus(q,3,4,4);setwin_off(q);
  q=new_dev(0,31,2,0x8086,0xa121,5,0x80,0);bar32(q,0,0xf7f00000,0x4000);
  q=new_dev(0,31,3,0x8086,0xa170,4,3,0);bar64(q,0,0x2ffff20000ULL,0x4000,0);bar64(q,4,gAperLo,0x10000,0);
  q=new_dev(0,31,4,0x8086,0xa123,0xc,5,0);bar64(q,0,0x2ffff24000ULL,0x1000,0);bario(q,4,0xf000,0x20);
  q=new_dev(0,22,0,0x8086,0xa13a,7,0x80,0);bar64(q,0,0x2ffff25000ULL,0x1000,0);
  for(int i=8;i<gNM;i++){gH[gNH].kind=1;gH[gNH++].obj=&gM[i];}
  if(arm)write_file("sim/usb/H1108.ON","H110-RX580-8192-ONCE");
  if(arm==1)write_file("sim/usb/rebar.log",READY "\n");
}
static int original(void){
  return !uncertain && !changed && !gWriteEnabled && bar_live(T.gpu,0)==0xe0000000 &&
    bar_live(T.gpu,2)==0xf0000000 && win_base(T.rp)==0xe0000000 && win_limit(T.rp)==0xf01fffff &&
    rebar_code(T.gpu)==8 && *c16(T.gpu,4)==6 && gGopMode.FrameBufferBase==0xe0000000;
}
__declspec(dllexport) int test(void){
  fixture(0);run();if(!has(READY))printf("%s\n",gLog);
  CHECK(has(READY)&&!gNEv&&gStarted&&original(),"probe");
  fixture(2);run();CHECK(!gNEv&&has(READY),"no previous log");
  fixture(1);run();if(!atBoot)printf("%s\n",gLog);
  CHECK(atBoot&&has("APPLIED")&&!gViolations&&!gCtrlWriteWithDecodeOn&&!gConWhileOff,"handoff");
  CHECK(original(),"boot return rollback");
  CHECK(!fopen("sim/usb/H1108.ON","rb"),"marker consumed");
  fixture(1);T.gpu->reject_rebar=1;run();CHECK(!atBoot&&original()&&has("rollback verified"),"reject");
  fixture(1);T.rp->ro_win=1;run();CHECK(!atBoot&&original()&&has("rollback verified"),"locked bridge");
  fixture(1);T.gpu->bar2_stuck=1;run();CHECK(!atBoot&&original()&&has("rollback verified"),"stuck bar");
  fixture(1);gAperLo++;run();CHECK(!gNEv,"different aperture");
  fixture(1);gMMFail=1;run();CHECK(!gNEv,"missing map");
  fixture(1);mm_add(0,BASE8G,4096);run();CHECK(!gNEv,"reserved");
  fixture(1);mm_add(7,BASE8G,4096);run();CHECK(!gNEv,"RAM");
  fixture(1);setwin(&gM[6],BASE8G,END8G);run();CHECK(!gNEv,"active port");
  fixture(1);*c32(T.gpu,0)=0x12341002;run();CHECK(!gNEv,"wrong GPU");
  fixture(1);gGopHandle->kind=0;run();CHECK(!gNEv,"missing GOP");
  fixture(1);bar64(&gM[4],0,BASE8G,0x4000,0);run();CHECK(!gNEv,"new BAR collision");
  fixture(1);gH[0].kind=0;run();CHECK(!gNEv,"incomplete scan");
  fixture(1);gLogicalBars=0;run();CHECK(atBoot&&original(),"physical numbering");
  fixture(1);gM[7].bus=6;run();CHECK(!gNEv&&has("A118 has a device"),"busy A118");
  fixture(1);gM[7].bus=2;run();CHECK(!gNEv&&has("A114 has a device"),"busy A114");
  fixture(1);setbus(&gM[8],0,4,6);run();CHECK(!gNEv&&has("A118 has a device"),"occupied downstream bus");
  fixture(1);setbus(&gM[8],0,0,0);run();CHECK(!gNEv,"invalid bridge");
  fixture(0);run();CHECK(has(READY)&&!gNEv&&has("05:00.0 10EC:8168"),"actual NIC location");
  fixture(1);mm_add(0,0x22001ff000ULL,4096);run();CHECK(!gNEv,"end of companion");
  fixture(1);mm_add(7,0x2100000000ULL,4096);run();CHECK(!gNEv,"upper half RAM");
  fixture(1);*c32(T.gpu,0x204)&=~(1u<<17);run();CHECK(!gNEv,"missing size bit");
  fixture(1);write_file("sim/usb/rebar.log","H110-P2 PROBE READY 512\n");run();CHECK(!gNEv,"stale 512 log");
  fixture(1);write_file("sim/usb/H1108.ON","H110-RX580-512-ONCE");run();CHECK(!gNEv,"stale 512 key");
  printf("Tests passed %d, failed %d\n",gPass,gFail);fflush(NULL);return gFail;
}
