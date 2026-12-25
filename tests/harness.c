/*
 * Banco de pruebas de ReBarLab: firmware UEFI simulado (PCI, ReBAR, sistema de archivos).
 * Compila el MISMO codigo fuente (rebarlab.c) con -DHOST_TEST y lo ejecuta en Linux.
 */
#define HOST_TEST 1
#include "../src/rebarlab.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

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
static int gRealLayout;       /* 1 = topologia copiada del log real del usuario */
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

/* Topologia REAL del usuario (copiada de su rebar.log): su BIOS reparte los BAR de 64 bits desde 0x800000000 y los deja apretados. */
static void build_topology_real(void) {
  gNM = 0; gNEv = 0; gViolations = 0; gCtrlWriteWithDecodeOn = 0; memset(gM, 0, sizeof gM);
  MDev *host = new_dev(0, 0, 0, 0x8086, 0x0150, 0x06, 0x00, 0);
  *c32(host, 0x60) = (UINT32)gEcamBase | (2u << 1) | 1; *c32(host, 0x64) = (UINT32)(gEcamBase >> 32);   /* PCIEXBAR: 64 MB (buses 0-63) */
  MDev *rp = new_dev(0, 1, 0, 0x8086, 0x0151, 0x06, 0x04, 1); setbus(rp, 0, 1, 1); setwin(rp, 0x800000000ULL, 0x8101FFFFFULL);
  MDev *gpu = new_dev(1, 0, 0, 0x1002, 0x67DF, 0x03, 0x00, 0);
  bar64(gpu, 0, 0x800000000ULL, 0x10000000ULL, 1); bar64(gpu, 2, 0x810000000ULL, 0x200000ULL, 1);
  bario(gpu, 4, 0xE000, 0x100); bar32(gpu, 5, 0xF7E00000ULL, 0x40000ULL);
  gpu->rebar_off = 0x200; gpu->rebar_mask = 0x3F000u >> 4;
  *c32(gpu, 0x100) = 0x0001 | (1u << 16) | (0x200u << 20);
  *c32(gpu, 0x200) = 0x0015 | (1u << 16); *c32(gpu, 0x204) = 0x3F000u; *c32(gpu, 0x208) = (1u << 5) | (8u << 8);
  *c16(gpu, 4) = 0x0007;
  gpu->ext_fail = 1;                                                    /* el PciIo de su Aptio IV no entrega >= 0x100 */
  MDev *aud = new_dev(1, 0, 1, 0x1002, 0xAAF0, 0x04, 0x03, 0); bar64(aud, 0, 0xF7E60000ULL, 0x4000, 0);
  MDev *e1 = new_dev(0, 0x1A, 0, 0x8086, 0x1C2D, 0x0C, 0x03, 0); bar32(e1, 0, 0xF7F02000ULL, 0x1000);
  MDev *hda = new_dev(0, 0x1B, 0, 0x8086, 0x1C20, 0x04, 0x03, 0); bar64(hda, 0, 0x81EF00000ULL, 0x4000, 0);
  MDev *rp0 = new_dev(0, 0x1C, 0, 0x8086, 0x1C10, 0x06, 0x04, 1); setbus(rp0, 0, 2, 2); setwin_off(rp0);
  MDev *rp3 = new_dev(0, 0x1C, 3, 0x8086, 0x1C16, 0x06, 0x04, 1); setbus(rp3, 0, 3, 3); setwin(rp3, 0x810400000ULL, 0x8104FFFFFULL);
  MDev *n3 = new_dev(3, 0, 0, 0x10EC, 0x8168, 0x02, 0x00, 0); bario(n3, 0, 0xD000, 0x100); bar64(n3, 2, 0xF7D00000ULL, 0x1000, 0); bar64(n3, 4, 0x810400000ULL, 0x4000, 1);
  MDev *rp5 = new_dev(0, 0x1C, 5, 0x8086, 0x1C1A, 0x06, 0x04, 1); setbus(rp5, 0, 4, 4); setwin(rp5, 0x810300000ULL, 0x8103FFFFFULL);
  MDev *n4 = new_dev(4, 0, 0, 0x10EC, 0x8136, 0x02, 0x00, 0); bario(n4, 0, 0xC000, 0x100); bar64(n4, 2, 0xF7C00000ULL, 0x1000, 0); bar64(n4, 4, 0x810300000ULL, 0x4000, 1);
  MDev *e2 = new_dev(0, 0x1D, 0, 0x8086, 0x1C26, 0x0C, 0x03, 0); bar32(e2, 0, 0xF7F01000ULL, 0x1000);
  (void)new_dev(0, 0x1F, 0, 0x8086, 0x1C5C, 0x06, 0x01, 0);
  MDev *sata = new_dev(0, 0x1F, 2, 0x8086, 0x1C02, 0x01, 0x06, 0);
  bario(sata, 0, 0xF070, 0x10); bario(sata, 1, 0xF060, 0x10); bario(sata, 2, 0xF050, 0x10); bario(sata, 3, 0xF040, 0x10); bario(sata, 4, 0xF020, 0x20); bar32(sata, 5, 0xF7F00000ULL, 0x1000);
  MDev *smb = new_dev(0, 0x1F, 3, 0x8086, 0x1C22, 0x0C, 0x05, 0); bar64(smb, 0, 0x81EF05000ULL, 0x1000, 0); bario(smb, 4, 0xF000, 0x20);
  (void)e1; (void)hda; (void)rp0; (void)rp3; (void)n3; (void)rp5; (void)n4; (void)e2; (void)sata; (void)smb;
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
static EFI_STATUS EFIAPI b_start(EFI_HANDLE i, UINTN *s, CHAR16 **d) { gStarted++; return 0; }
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
static char *read_file(const char *path) {
  FILE *f = fopen(path, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  char *b = calloc(1, (size_t)n + 1); fread(b, 1, (size_t)n, f); fclose(f); return b;
}
static void rmrf_files(const char *dir) { char cmd[600]; snprintf(cmd, sizeof cmd, "rm -rf '%s' && mkdir -p '%s'", dir, dir); (void)!system(cmd); }

static UINT8 gDpBase[2][64];
static void setup_env(const char *cfgtext) {
  char usb[560], esp[560], cmd[1200];
  snprintf(usb, sizeof usb, "%s/usb", gTmp); snprintf(esp, sizeof esp, "%s/esp", gTmp);
  rmrf_files(usb); rmrf_files(esp);
  snprintf(cmd, sizeof cmd, "mkdir -p '%s/EFI/BOOT' '%s/EFI/Microsoft/Boot'", usb, esp); (void)!system(cmd);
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
  if (gRealLayout) build_topology_real(); else build_topology();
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
  gIncomplete = 0; gQuiet = 0; gQuietFrom = 0; gExtFail = 0; gMemMapOk = 0; gEcamOn = 0; gNEcam = 0; gNAper = 0; gAltT = 0;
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
static void T_(const char *n) { printf("[%s]\n", n); }

static void check_usb_log(void) {
  char p[600]; snprintf(p, sizeof p, "%s/usb/rebar.log", gTmp);
  char *f = read_file(p);
  CHECK(f != NULL, "rebar.log no se escribio en el USB");
  if (f) { CHECK(strcmp(f, gLog) == 0, "rebar.log del USB difiere del registro en memoria (len %zu vs %zu)", strlen(f), (size_t)gLogLen); free(f); }
}

int main(int argc, char **argv) {
  snprintf(gTmp, sizeof gTmp, "%s", argc > 1 ? argv[1] : "/tmp/rebarlab_test");
  gLogicalBars = (argc > 2 && strcmp(argv[2], "logical") == 0);
  gMmRd = mock_rd; gMmWr = mock_wr;
  printf("##### numeracion de BAR del PciBus: %s #####\n", gLogicalBars ? "LOGICA (como AMI)" : "por registro (como EDK2)");
  char cmd[600]; snprintf(cmd, sizeof cmd, "mkdir -p '%s'", gTmp); (void)!system(cmd);
  int bits = PhysBits();

  T_("1. formateador y analizador");
  { char b[64]; Fmt(b, sizeof b, "%02X|%04X|%X|%u|%d|%s|%5u|%%", U(0xA), U(0x1C2D), U(0x800000000ULL), U(42), (INT64)-7, "ok", U(12));
    CHECK(strcmp(b, "0A|1C2D|800000000|42|-7|ok|   12|%") == 0, "Fmt dio '%s'", b);
    CHECK(ParseNum("0xA") == 10 && ParseNum("11") == 11 && ParseNum("0x1002") == 0x1002, "ParseNum");
    char tiny[6]; Fmt(tiny, sizeof tiny, "%s", "abcdefghij"); CHECK(strlen(tiny) == 5, "Fmt desborda el buffer"); }

  T_("2. probe sobre la topologia real: no escribe nada, plan viable, arranca Windows");
  setup_env("mode=probe\nsize=10\n");
  run();
  CHECK(gNEv == 0, "probe hizo %d escrituras PCI", gNEv);
  CHECK(has("VIABLE") && has("RESULTADO (probe)"), "no dijo VIABLE");
  CHECK(has("BAR2") && has("0x840000000"), "no planeo mover BAR2 a 0x840000000");
  CHECK(rebar_code(T.gpu) == 8 && bar_live(T.gpu, 0) == 0x800000000ULL, "el probe altero la GPU");
  CHECK(gLoaded == 1 && gStarted == 1, "no arranco Windows (loaded=%d started=%d)", gLoaded, gStarted);
  { UINT8 *d = gLoadedDp; CHECK(d[4] == 2, "arranco desde el volumen equivocado (id %d)", d[4]);
    const CHAR16 *want = u"\\EFI\\Microsoft\\Boot\\bootmgfw.efi"; UINTN wl = 0; while (want[wl]) wl++;
    CHECK(gLoadedDpLen == 10 - 4 + 4 + (wl + 1) * 2 + 4 && d[6] == 4 && d[7] == 4, "ruta de dispositivo mal formada (len %llu)", (unsigned long long)gLoadedDpLen);
    CHECK(memcmp(d + 10, want, (wl + 1) * 2) == 0, "nombre de archivo UCS-2 incorrecto");
    CHECK(d[gLoadedDpLen - 4] == 0x7F && d[gLoadedDpLen - 3] == 0xFF, "falta nodo final"); }
  check_usb_log();

  T_("3. apply 1 GB: la secuencia y el resultado");
  setup_env("mode=apply\nsize=10\nmaxsize=11\n");
  run();
  CHECK(has("RESULTADO: OK"), "no reporto OK");
  CHECK(rebar_code(T.gpu) == 10, "codigo ReBAR = %d", rebar_code(T.gpu));
  CHECK(bar_live(T.gpu, 0) == 0x800000000ULL, "BAR0 cambio de base: 0x%llX", (unsigned long long)bar_live(T.gpu, 0));
  CHECK(bar_live(T.gpu, 2) == 0x840000000ULL, "BAR2 en 0x%llX", (unsigned long long)bar_live(T.gpu, 2));
  CHECK(win_base(T.rp) == 0x800000000ULL && win_limit(T.rp) == 0x8401FFFFFULL, "ventana 0x%llX-0x%llX", (unsigned long long)win_base(T.rp), (unsigned long long)win_limit(T.rp));
  CHECK((*c32(T.rp, 0x24) & 0xF) == 1 && (*c32(T.rp, 0x24) >> 16 & 0xF) == 1, "se perdio el bit de 64 bits del puente");
  CHECK(*c16(T.gpu, 4) == 0x0007, "comando de la GPU no restaurado: 0x%X", *c16(T.gpu, 4));
  CHECK(gCtrlWriteWithDecodeOn == 0, "ReBAR se escribio con la decodificacion encendida");
  CHECK(gViolations == 0, "%d escrituras de BAR mal alineadas", gViolations);
  CHECK(gWriteEnabled == 0, "quedo habilitada la escritura");
  CHECK(gConWhileOff == 0, "escribio en pantalla %d veces con la GPU sin decodificar", gConWhileOff);
  CHECK(strstr(gConBuf, "[6/6]") != NULL && strstr(gConBuf, "[2/6]") != NULL && strstr(gConBuf, "RESULTADO: OK") != NULL, "el volcado final a pantalla no incluyo los pasos silenciados");
  { int first_cmd = -1, ctrl = -1, move = -1, last_cmd = -1, win = -1;
    for (int i = 0; i < gNEv; i++) {
      if (gEv[i].dev == (int)(T.gpu - gM) && gEv[i].off == 4) { if (first_cmd < 0) first_cmd = i; last_cmd = i; }
      if (gEv[i].dev == (int)(T.gpu - gM) && gEv[i].off == 0x208) ctrl = i;
      if (gEv[i].dev == (int)(T.gpu - gM) && gEv[i].off == 0x18) move = i;
      if (gEv[i].dev == (int)(T.rp - gM) && gEv[i].off == 0x24) win = i;
    }
    CHECK(first_cmd < win && win < ctrl && ctrl < move && move < last_cmd, "orden incorrecto: cmd0=%d ventana=%d ctrl=%d mover=%d cmdN=%d", first_cmd, win, ctrl, move, last_cmd);
    CHECK(gEv[first_cmd].val == 0x0000, "no apago la decodificacion (0x%X)", gEv[first_cmd].val);
    { int f24 = -1; for (int i = 0; i < gNEv; i++) if (gEv[i].dev == (int)(T.rp - gM) && gEv[i].off == 0x24) { f24 = i; break; }
      CHECK(f24 >= 0 && (gEv[f24].val & 0xFFF0) == 0xFFF0 && ((gEv[f24].val >> 16) & 0xFFF0) == 0, "la ventana no se invalido antes de reescribirla (0x%X)", f24 >= 0 ? gEv[f24].val : 0); }
    CHECK(gEv[last_cmd].val == 0x0007, "no restauro el comando"); }
  check_usb_log();

  T_("4. apply 2 GB y el tope maxsize");
  setup_env("mode=apply\nsize=11\nmaxsize=11\n"); run();
  CHECK(rebar_code(T.gpu) == 11 && bar_live(T.gpu, 2) == 0x880000000ULL && win_limit(T.rp) == 0x8801FFFFFULL, "2 GB: code=%d bar2=0x%llX lim=0x%llX", rebar_code(T.gpu), (unsigned long long)bar_live(T.gpu, 2), (unsigned long long)win_limit(T.rp));
  setup_env("mode=apply\nsize=13\nmaxsize=11\n"); run();
  CHECK(rebar_code(T.gpu) == 11, "el tope maxsize=11 no se respeto (codigo %d)", rebar_code(T.gpu));
  setup_env("mode=apply\nsize=12\nmaxsize=12\n"); run();
  CHECK(rebar_code(T.gpu) == 12 && bar_live(T.gpu, 2) == 0x900000000ULL && gViolations == 0, "4 GB: code=%d bar2=0x%llX", rebar_code(T.gpu), (unsigned long long)bar_live(T.gpu, 2));
  setup_env("mode=apply\nsize=9\nmaxsize=11\n"); T.gpu->rebar_mask = (1u << 8) | (1u << 11);   /* solo 256MB y 2GB */
  run();
  CHECK(rebar_code(T.gpu) == 8, "pidio 512MB sin soporte: debia elegir <=512MB soportado (256MB, ya actual), codigo %d", rebar_code(T.gpu));

  T_("5. conflicto con otro dispositivo en 0x840000000: aborta sin tocar nada");
  setup_env("mode=apply\nsize=10\n");
  { MDev *x = new_dev(3, 0, 0, 0x144D, 0xA808, 0x01, 0x08, 0); bar64(x, 0, 0x840000000ULL, 0x4000, 1); gMainDevs[gNM - 1] = x;
    gH[gNH].kind = 1; gH[gNH].obj = x; gNH++;
    MDev *y = new_dev(5, 0, 0, 0x144D, 0xA809, 0x01, 0x08, 0); bar64(y, 0, 0x820000000ULL, 0x4000, 1); gMainDevs[gNM - 1] = y;   /* tambien el destino del plan de 512 MB */
    gH[gNH].kind = 1; gH[gNH].obj = y; gNH++; }
  run();
  CHECK(has("CONFLICTO"), "no detecto el conflicto");
  CHECK(gNEv == 0 && rebar_code(T.gpu) == 8, "toco la GPU a pesar del conflicto (%d escrituras)", gNEv);

  T_("6. GPU sin capacidad ReBAR");
  setup_env("mode=apply\nsize=10\n"); *c32(T.gpu, 0x100) = 0; run();
  CHECK(has("NO EXPONE") && gNEv == 0, "tratamiento de GPU sin ReBAR");

  T_("7. la GPU rechaza el tamanio: se revierte todo");
  setup_env("mode=apply\nsize=10\n"); T.gpu->reject_rebar = 1; run();
  CHECK(has("no acepto") && has("FALLO"), "no detecto el rechazo");
  CHECK(rebar_code(T.gpu) == 8 && bar_live(T.gpu, 2) == 0x810000000ULL && win_limit(T.rp) == 0x8101FFFFFULL && *c16(T.gpu, 4) == 0x0007,
        "reversion incompleta: code=%d bar2=0x%llX lim=0x%llX cmd=0x%X", rebar_code(T.gpu), (unsigned long long)bar_live(T.gpu, 2), (unsigned long long)win_limit(T.rp), *c16(T.gpu, 4));

  T_("8. BAR0 desalineada: aborta; con allowmove=1 la mueve");
  setup_env("mode=apply\nsize=10\n");
  bar64(T.gpu, 0, 0x810000000ULL, 0x10000000ULL, 1); bar64(T.gpu, 2, 0x820000000ULL, 0x200000ULL, 1); setwin(T.rp, 0x810000000ULL, 0x8201FFFFFULL);
  run();
  CHECK(has("no esta alineada") && gNEv == 0, "no aborto por desalineacion");
  setup_env("mode=apply\nsize=10\nallowmove=1\n");
  bar64(T.gpu, 0, 0x810000000ULL, 0x10000000ULL, 1); bar64(T.gpu, 2, 0x820000000ULL, 0x200000ULL, 1); setwin(T.rp, 0x810000000ULL, 0x8201FFFFFULL);
  run();
  CHECK(has("RESULTADO: OK") && bar_live(T.gpu, 0) == 0x840000000ULL && gViolations == 0, "allowmove: bar0=0x%llX viol=%d", (unsigned long long)bar_live(T.gpu, 0), gViolations);

  T_("9. filtro de fabricante y configuracion ausente");
  setup_env("mode=apply\nvendor=0x10DE\n"); run();
  CHECK(has("No se encontro ninguna GPU") && gNEv == 0, "filtro de vendor");
  setup_env(NULL); run();
  CHECK(has("rebar.cfg no encontrado") && gNEv == 0 && !gCfg.apply, "sin rebar.cfg debe ser probe");

  T_("10. analizador de rebar.cfg: CRLF, comentarios, espacios, hex");
  setup_env("# comentario\r\n; otro\r\n  mode = apply \r\nSIZE=0xA\r\nmaxsize=11\r\nchain=0\r\npause=0\r\nallowmove=0\r\nvendor=0x1002\r\n");
  run();
  CHECK(gCfg.apply == 1 && gCfg.size == 10 && gCfg.chain == 0 && gCfg.pause == 0, "cfg: apply=%d size=%d chain=%d pause=%d", gCfg.apply, gCfg.size, gCfg.chain, gCfg.pause);
  CHECK(gLoaded == 0 && gStallCalls == 0, "con chain=0 no debia arrancar Windows");

  T_("11. limite de direccionamiento de la CPU");
  setup_env("mode=apply\nsize=10\n");
  { UINT64 top = 1ULL << bits, b0 = top - 0x40000000ULL;
    bar64(T.gpu, 0, b0, 0x10000000ULL, 1); bar64(T.gpu, 2, b0 + 0x10000000ULL, 0x200000ULL, 1); setwin(T.rp, b0, b0 + 0x102FFFFFULL); }
  run();
  CHECK(has("excede lo que direcciona la CPU") && gNEv == 0, "no detecto que el rango excede la CPU");

  T_("13. mapa de memoria: RAM sobre el destino aborta; MMIO/Reserved no dan falso conflicto");
  setup_env("mode=apply\nsize=10\n"); mm_add(7, 0x820000000ULL, 0x30000000ULL); run();
  CHECK(has("CONFLICTO") && has("memoria (tipo 7)") && gNEv == 0, "no detecto RAM en el destino de BAR2");
  setup_env("mode=apply\nsize=10\n"); mm_add(7, 0x800000000ULL, 0x40000000ULL); run();
  CHECK(has("CONFLICTO") && has("BAR0 nuevo") && gNEv == 0, "no detecto RAM encima de BAR0");
  setup_env("mode=apply\nsize=10\n"); gMMFail = 1; run();
  CHECK(has("mapa de memoria") && has("Abortado") && gNEv == 0, "sin mapa de memoria debia abortar");

  T_("14. BAR0 por debajo de 4 GB y BAR no prefetchable pisado: abortan");
  setup_env("mode=apply\nsize=10\n"); bar64(T.gpu, 0, 0xC0000000ULL, 0x10000000ULL, 1); bar64(T.gpu, 2, 0xD0000000ULL, 0x200000ULL, 1); run();
  CHECK(has("por debajo de 4 GB") && gNEv == 0, "BAR0 bajo 4 GB debia abortar");
  setup_env("mode=apply\nsize=10\n"); bar64(T.gpu, 2, 0x810000000ULL, 0x200000ULL, 0); run();
  CHECK(has("no es prefetchable") && gNEv == 0, "BAR no prefetchable pisado debia abortar");

  T_("15. PciIo no deja leer la configuracion extendida: resultado NO CONCLUYENTE, no 'no hay ReBAR'");
  setup_env("mode=apply\nsize=10\n"); T.gpu->ext_fail = 1; gSTm.NumberOfTableEntries = 0; run();
  CHECK(has("NO CONCLUYENTE") && !has("NO EXPONE") && gNEv == 0, "ext_fail mal clasificado");
  setup_env("mode=apply\nsize=10\n"); T.gpu->ext_ones = 1; gSTm.NumberOfTableEntries = 0; run();
  CHECK(has("NO CONCLUYENTE") && !has("NO EXPONE") && gNEv == 0, "lectura todo unos mal clasificada");

  T_("16. la ventana del puente no se escribe: se detecta y se revierte");
  setup_env("mode=apply\nsize=10\n"); T.rp->ro_win = 1; run();
  CHECK(has("no quedo como se pidio") && has("FALLO"), "no detecto la ventana sin escribir");
  CHECK(rebar_code(T.gpu) == 8 && bar_live(T.gpu, 2) == 0x810000000ULL && *c16(T.gpu, 4) == 0x0007, "tras fallo de ventana: code=%d bar2=0x%llX cmd=0x%X", rebar_code(T.gpu), (unsigned long long)bar_live(T.gpu, 2), *c16(T.gpu, 4));
  CHECK(gConWhileOff == 0, "pantalla con GPU apagada (%d)", gConWhileOff);

  T_("17. BAR0 se descoloca al redimensionar: se detecta y se restaura la base");
  setup_env("mode=apply\nsize=10\n"); T.gpu->bar0_scramble = 1; run();
  CHECK(has("Verificacion fallida") && has("FALLO"), "no detecto que BAR0 cambio de base");
  CHECK(rebar_code(T.gpu) == 8 && bar_live(T.gpu, 0) == 0x800000000ULL && bar_live(T.gpu, 2) == 0x810000000ULL && win_limit(T.rp) == 0x8101FFFFFULL && *c16(T.gpu, 4) == 0x0007,
        "restauracion: code=%d bar0=0x%llX bar2=0x%llX lim=0x%llX", rebar_code(T.gpu), (unsigned long long)bar_live(T.gpu, 0), (unsigned long long)bar_live(T.gpu, 2), (unsigned long long)win_limit(T.rp));

  T_("18. reversion: el tamanio ReBAR se restaura ANTES que las direcciones de los BAR");
  setup_env("mode=apply\nsize=10\n"); T.gpu->bar2_stuck = 1; run();
  CHECK(has("Verificacion fallida") && has("FALLO"), "no detecto BAR2 atascado");
  { int g = (int)(T.gpu - gM), iMove = -1, iCtrlRestore = -1, firstBarAfter = -1;
    for (int i = 0; i < gNEv; i++) { if (gEv[i].dev == g && gEv[i].off == 0x18 && iMove < 0) iMove = i; if (gEv[i].dev == g && gEv[i].off == 0x208) iCtrlRestore = i; }
    for (int i = iMove + 2; i < gNEv; i++) if (gEv[i].dev == g && (gEv[i].off == 0x10 || gEv[i].off == 0x14 || gEv[i].off == 0x18 || gEv[i].off == 0x1C)) { firstBarAfter = i; break; }
    CHECK(iMove >= 0 && iCtrlRestore > iMove && firstBarAfter > iCtrlRestore && gEv[iCtrlRestore].val == (UINT32)((1u << 5) | (8u << 8)),
          "orden de reversion incorrecto: mover=%d ctrl_restaurado=%d primer_BAR_despues=%d", iMove, iCtrlRestore, firstBarAfter); }
  CHECK(rebar_code(T.gpu) == 8 && *c16(T.gpu, 4) == 0x0007, "tras la reversion: code=%d cmd=0x%X", rebar_code(T.gpu), *c16(T.gpu, 4));

  T_("19. valores de configuracion extremos: sin UB, con topes");
  setup_env("mode=apply\nsize=99\nmaxsize=99\npause=9999\nchain=0\n"); run();
  CHECK(rebar_code(T.gpu) >= 8 && rebar_code(T.gpu) <= 13, "size=99: codigo %d", rebar_code(T.gpu));
  CHECK(gStallCalls <= 120, "pause sin tope (%d esperas)", gStallCalls);
  setup_env("mode=probe\nsize=0\nmaxsize=0\n"); run();
  CHECK(gNEv == 0, "size=0 escribio");

  T_("20. PC REAL: PciIo sin config extendida -> MMCONFIG; en su sitio NO cabe; hay plan de reubicacion (probe)");
  gRealLayout = 1; setup_env("mode=probe\nsize=10\nmaxsize=11\n"); run();
  CHECK(has("Usando MMCONFIG en 0xF8000000 (tabla ACPI MCFG)"), "no uso MMCONFIG por MCFG");
  CHECK(has("Capacidad Resizable BAR encontrada") && !has("NO CONCLUYENTE"), "no encontro la capacidad ReBAR");
  CHECK(has("CONFLICTO: BAR0 nuevo 0x800000000-0x83FFFFFFF pisa a 00:1B.0 BAR0"), "no detecto que crecer en su sitio pisa a otros dispositivos");
  CHECK(has("en su sitio NO es viable, pero SI hay plan reubicando BAR0 a 0x840000000"), "no propuso reubicar BAR0 a 0x840000000");
  CHECK(!has("VIABLE.") && gNEv == 0, "probe: no debia haber plan viable ni escrituras (%d)", gNEv);
  CHECK(gLoaded == 1 && gStarted == 1, "no arranco Windows");
  CHECK(bar_live(T.gpu, 0) == 0x800000000ULL && rebar_code(T.gpu) == 8, "el probe altero la GPU");

  T_("21. PC REAL (ventana ancha, no ajustada): apply con allowmove=1 reubica BAR0 y BAR2 juntos (BAR2 pegado debajo), ajusta ventana y GOP");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); run();
  CHECK(has("RESULTADO: OK"), "no reporto OK");
  CHECK(rebar_code(T.gpu) == 10, "codigo ReBAR = %d", rebar_code(T.gpu));
  CHECK(bar_live(T.gpu, 0) == 0x840000000ULL && bar_live(T.gpu, 2) == 0x83FE00000ULL, "BAR0=0x%llX BAR2=0x%llX", (unsigned long long)bar_live(T.gpu, 0), (unsigned long long)bar_live(T.gpu, 2));
  CHECK(win_base(T.rp) == 0x83FE00000ULL && win_limit(T.rp) == 0x87FFFFFFFULL, "ventana 0x%llX-0x%llX", (unsigned long long)win_base(T.rp), (unsigned long long)win_limit(T.rp));
  CHECK(bar_live(T.gpu, 4 + 0) != 0 && *c16(T.gpu, 4) == 0x0007, "comando no restaurado: 0x%X", *c16(T.gpu, 4));
  CHECK(gGopMode.FrameBufferBase == 0x840000000ULL, "la GOP no se ajusto: 0x%llX", (unsigned long long)gGopMode.FrameBufferBase);
  CHECK(gCtrlWriteWithDecodeOn == 0 && gViolations == 0 && gConWhileOff == 0, "ctrlOn=%d viol=%d pantalla=%d", gCtrlWriteWithDecodeOn, gViolations, gConWhileOff);
  { int g = (int)(T.gpu - gM), r = (int)(T.rp - gM), first_cmd = -1, last_cmd = -1, win = -1, ctrl = -1, move = -1;
    for (int i = 0; i < gNEv; i++) {
      if (gEv[i].dev == g && gEv[i].off == 4) { if (first_cmd < 0) first_cmd = i; last_cmd = i; }
      if (gEv[i].dev == r && gEv[i].off == 0x24) win = i;
      if (gEv[i].dev == g && gEv[i].off == 0x208) ctrl = i;
      if (gEv[i].dev == g && gEv[i].off == 0x10 && move < 0) move = i;
    }
    CHECK(first_cmd < win && win < ctrl && ctrl < move && move < last_cmd, "orden: cmd0=%d ventana=%d ctrl=%d mover=%d cmdN=%d", first_cmd, win, ctrl, move, last_cmd); }

  T_("22. PC REAL: la ventana MMIO64 del host bridge es muy pequena -> no hay hueco, no se toca nada");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); gAperHi = 0x81FFFFFFFULL; run();
  CHECK(gNEv == 0 && rebar_code(T.gpu) == 8, "toco la GPU sin hueco (%d escrituras)", gNEv);
  CHECK(has("No hay un hueco libre") && has("RESULTADO: SIN CAMBIOS"), "no informo de falta de hueco");

  T_("23. PC REAL: sin RootBridgeIo no se conoce la ventana -> no se reubica");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); gRbHandle->kind = 0; run();
  CHECK(gNEv == 0 && has("Ventana MMIO del host bridge: no disponible") && has("No conozco la ventana MMIO"), "sin RootBridgeIo debia abortar la reubicacion");

  T_("24. MMCONFIG: base de MCFG falsa -> validacion cruzada la descarta y se usa el PCIEXBAR del chipset");
  gRealLayout = 1; setup_env("mode=probe\n"); gMcfgReported = 0xE0000000ULL; build_acpi(); run();
  CHECK(has("no supera la validacion cruzada") && has("PCIEXBAR del chipset") && has("Capacidad Resizable BAR encontrada"), "no recurrio al PCIEXBAR");

  T_("25. MMCONFIG: ni MCFG ni PCIEXBAR -> resultado NO CONCLUYENTE y nada que escribir");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nallowmove=1\n"); gSTm.NumberOfTableEntries = 0; *c32(&gM[0], 0x60) = 0; run();
  CHECK(has("No encontre un MMCONFIG utilizable") && has("NO CONCLUYENTE") && gNEv == 0, "debia ser no concluyente");

  T_("26. PC REAL (log del usuario): Configuration solo lista lo asignado -> ventana estimada = fin de RAM .. ultimo BAR (como el ACPI) y plan de reubicacion (probe)");
  gRealLayout = 1; setup_env("mode=probe\nsize=10\nmaxsize=11\n"); gAperLo = 0x800000000ULL; gAperHi = 0x8104FFFFFULL; gAperLo2 = 0x81EF00000ULL; gAperHi2 = 0x81EF05FFFULL; run();
  CHECK(has("Ventana MMIO de 64 bits del host bridge: 0x800000000 - 0x8104FFFFF") && has("Ventana MMIO de 64 bits del host bridge: 0x81EF00000 - 0x81EF05FFF"), "no listo las ventanas informadas");
  CHECK(has("es lo OCUPADO, no el limite del host bridge") && has("Ventana estimada: 0x41F000000 - 0x81EF05FFF"), "no estimo la ventana del ACPI (fin de RAM .. ultimo BAR)");
  CHECK(!has("Ventana estimada: 0x41F000000 - 0xFFFFFFFFF") && !has("hasta el limite fisico"), "subio la ventana hasta el limite de la CPU");
  CHECK(has("El rango 0x800000000-0x8401FFFFF queda fuera de la ventana MMIO de 64 bits") && !has("No hay un hueco libre"), "en su sitio debia quedar fuera de la ventana, pero la reubicacion SI debia encontrar hueco");
  CHECK(has("en su sitio NO es viable, pero SI hay plan reubicando BAR0 a 0x7C0000000"), "no propuso reubicar a 0x7C0000000 (dentro de la ventana del ACPI)");
  CHECK(gNEv == 0 && bar_live(T.gpu, 0) == 0x800000000ULL, "el probe escribio (%d)", gNEv);

  T_("27. PC REAL (log del usuario): apply con allowmove=1 -> BAR0 a 0x7C0000000 (DENTRO de 0x41F000000-0x81EFFFFFF), BAR2 pegado debajo, ventana del puente");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); gAperLo = 0x800000000ULL; gAperHi = 0x8104FFFFFULL; gAperLo2 = 0x81EF00000ULL; gAperHi2 = 0x81EF05FFFULL; run();
  CHECK(has("RESULTADO: OK") && rebar_code(T.gpu) == 10, "no reporto OK, codigo=%d", rebar_code(T.gpu));
  CHECK(bar_live(T.gpu, 0) == 0x7C0000000ULL && bar_live(T.gpu, 2) == 0x7BFE00000ULL, "BAR0=0x%llX BAR2=0x%llX", (unsigned long long)bar_live(T.gpu, 0), (unsigned long long)bar_live(T.gpu, 2));
  CHECK(win_base(T.rp) == 0x7BFE00000ULL && win_limit(T.rp) == 0x7FFFFFFFFULL, "ventana 0x%llX-0x%llX", (unsigned long long)win_base(T.rp), (unsigned long long)win_limit(T.rp));
  CHECK(win_base(T.rp) >= 0x41F000000ULL && win_limit(T.rp) <= 0x81EFFFFFFULL && bar_live(T.gpu, 0) + 0x40000000ULL - 1 <= 0x81EFFFFFFULL, "queda fuera de la ventana ACPI real 0x41F000000-0x81EFFFFFF");
  CHECK(gCtrlWriteWithDecodeOn == 0 && gViolations == 0 && gConWhileOff == 0 && *c16(T.gpu, 4) == 0x0007, "ctrlOn=%d viol=%d pantalla=%d cmd=0x%X", gCtrlWriteWithDecodeOn, gViolations, gConWhileOff, *c16(T.gpu, 4));
  CHECK(gGopMode.FrameBufferBase == 0x7C0000000ULL, "GOP 0x%llX", (unsigned long long)gGopMode.FrameBufferBase);

  T_("28. ventana real (no ajustada a los BAR): no se amplia");
  gRealLayout = 1; setup_env("mode=probe\nsize=10\nmaxsize=11\n"); run();
  CHECK(!has("es lo OCUPADO") && has("Ventana MMIO de 64 bits del host bridge: 0x800000000 - 0xFFFFFFFFF"), "amplio una ventana que parecia real");

  T_("29. PC REAL: ventana ajustada y RAM hasta 0x7FFFFFFFF -> no hay espacio debajo y NO se sube mas alla de lo declarado");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); gAperLo = 0x800000000ULL; gAperHi = 0x8104FFFFFULL; gAperLo2 = 0x81EF00000ULL; gAperHi2 = 0x81EF05FFFULL;
  gMM[3].pages = 0x700000000ULL / 4096; run();
  CHECK(has("Ventana estimada: 0x800000000 - 0x81EF05FFF"), "la ventana estimada no es la esperada");
  CHECK(has("No hay un hueco libre") && has("RESULTADO: SIN CAMBIOS") && gNEv == 0 && rebar_code(T.gpu) == 8, "debia quedarse sin hueco y no tocar nada (%d escrituras)", gNEv);

  T_("30. ventana con borde inferior justo en el candidato: BAR2 no cabe debajo -> se coloca encima");
  gRealLayout = 1; setup_env("mode=apply\nsize=10\nmaxsize=11\nallowmove=1\n"); gAperLo = 0x840000000ULL; gAperHi = 0x8FFFFFFFFULL; run();
  CHECK(has("RESULTADO: OK") && rebar_code(T.gpu) == 10, "no reporto OK, codigo=%d", rebar_code(T.gpu));
  CHECK(bar_live(T.gpu, 0) == 0x840000000ULL && bar_live(T.gpu, 2) == 0x880000000ULL, "BAR0=0x%llX BAR2=0x%llX", (unsigned long long)bar_live(T.gpu, 0), (unsigned long long)bar_live(T.gpu, 2));
  CHECK(win_base(T.rp) == 0x840000000ULL && win_limit(T.rp) == 0x8801FFFFFULL, "ventana 0x%llX-0x%llX", (unsigned long long)win_base(T.rp), (unsigned long long)win_limit(T.rp));
  CHECK(gCtrlWriteWithDecodeOn == 0 && gViolations == 0 && gConWhileOff == 0, "ctrlOn=%d viol=%d pantalla=%d", gCtrlWriteWithDecodeOn, gViolations, gConWhileOff);

  T_("31. PC REAL (log del usuario): apply 2 GB con allowmove=1 -> BAR0 a 0x780000000 dentro de la ventana ACPI");
  gRealLayout = 1; setup_env("mode=apply\nsize=11\nmaxsize=11\nallowmove=1\n"); gAperLo = 0x800000000ULL; gAperHi = 0x8104FFFFFULL; gAperLo2 = 0x81EF00000ULL; gAperHi2 = 0x81EF05FFFULL; run();
  CHECK(has("RESULTADO: OK") && rebar_code(T.gpu) == 11, "no reporto OK, codigo=%d", rebar_code(T.gpu));
  CHECK(bar_live(T.gpu, 0) == 0x780000000ULL && bar_live(T.gpu, 2) == 0x77FE00000ULL, "BAR0=0x%llX BAR2=0x%llX", (unsigned long long)bar_live(T.gpu, 0), (unsigned long long)bar_live(T.gpu, 2));
  CHECK(win_base(T.rp) == 0x77FE00000ULL && win_limit(T.rp) == 0x7FFFFFFFFULL, "ventana 0x%llX-0x%llX", (unsigned long long)win_base(T.rp), (unsigned long long)win_limit(T.rp));
  CHECK(win_base(T.rp) >= 0x41F000000ULL && win_limit(T.rp) <= 0x81EFFFFFFULL, "fuera de la ventana ACPI real");
  CHECK(gCtrlWriteWithDecodeOn == 0 && gViolations == 0 && gConWhileOff == 0 && *c16(T.gpu, 4) == 0x0007 && gGopMode.FrameBufferBase == 0x780000000ULL, "ctrlOn=%d viol=%d pantalla=%d cmd=0x%X GOP=0x%llX", gCtrlWriteWithDecodeOn, gViolations, gConWhileOff, *c16(T.gpu, 4), (unsigned long long)gGopMode.FrameBufferBase);
  gRealLayout = 0;

  T_("12. sin volumen propio (gRoot nulo) no revienta");
  setup_env("mode=probe\n"); gLI.DeviceHandle = NULL; run();
  CHECK(has("modo=probe"), "no corrio sin volumen");

  printf("\n== %d comprobaciones OK, %d fallos ==\n", gPass, gFail);
  return gFail ? 1 : 0;
}
