/* Archivos en la tarjeta SD de Wii, con libfat. Reemplaza los lectores de GameCube, que en Wii no existen. */
#include "dnd_managed.h"
#include "dnd_storage.h"
#include <fat.h>
#include <sdcard/wiisd_io.h>
#include <stddef.h>
#include <unistd.h>

#include <ogc/lwp_watchdog.h>
#include <string.h>
static bool sd_ready;
/* Se cuenta lo que se le pide a la tarjeta: en una SD de verdad cada pedido tarda, y con esto se ve si algo lee de mas. */
unsigned dnd_sd_reads, dnd_sd_kb, dnd_sd_writes; unsigned long long dnd_sd_ticks;
static bool sd_read(DISC_INTERFACE *d, sec_t at, sec_t n, void *to) {
    unsigned long long t = gettime(); bool ok = __io_wiisd.readSectors(&__io_wiisd, at, n, to); dnd_sd_reads++; dnd_sd_kb += n / 2;
    dnd_sd_ticks += gettime() - t; (void)d; return ok;
}
static bool sd_write(DISC_INTERFACE *d, sec_t at, sec_t n, const void *from) { unsigned long long t = gettime(); bool ok = __io_wiisd.writeSectors(&__io_wiisd, at, n, from); dnd_sd_writes++; dnd_sd_ticks += gettime() - t; (void)d; return ok; }
static bool sd_start(DISC_INTERFACE *d) { (void)d; return true; }
static bool sd_there(DISC_INTERFACE *d) { (void)d; return __io_wiisd.isInserted(&__io_wiisd); }
static bool sd_erase(DISC_INTERFACE *d, sec_t at, sec_t n) { (void)d; return __io_wiisd.eraseSectors(&__io_wiisd, at, n); }
static bool sd_flush(DISC_INTERFACE *d) { (void)d; return __io_wiisd.flush(&__io_wiisd); }
static bool sd_stop(DISC_INTERFACE *d) { (void)d; return __io_wiisd.shutdown(&__io_wiisd); }
/* libfat trae 128 KB en paginas del tamano del cluster: con tarjetas comunes son 4 paginas de 32 KB, y entre la tabla, la carpeta y el archivo se
   releen todo el tiempo. Con muchas paginas chicas quedan a mano la tabla y las carpetas. */
#ifndef SD_PAGINA
#define SD_PAGINA 16
#define SD_PAGINAS 48
#endif
bool dnd_wii_sd_mount(void) {
    static union { DISC_INTERFACE d; unsigned char b[sizeof(DISC_INTERFACE)]; } u;
    if (sd_ready) return true;
    if (!__io_wiisd.startup(&__io_wiisd) || !__io_wiisd.isInserted(&__io_wiisd)) return false;
    memcpy(u.b, &__io_wiisd, sizeof u);      /* despues de arrancar, que es cuando se sabe el tamano */
#define PONER(campo, tipo, f) { tipo x = f; memcpy(u.b + offsetof(DISC_INTERFACE, campo), &x, sizeof x); }
    PONER(startup, FN_MEDIUM_STARTUP, sd_start) PONER(isInserted, FN_MEDIUM_ISINSERTED, sd_there) PONER(readSectors, FN_MEDIUM_READSECTORS, sd_read)
    PONER(writeSectors, FN_MEDIUM_WRITESECTORS, sd_write) PONER(eraseSectors, FN_MEDIUM_ERASESECTORS, sd_erase) PONER(flush, FN_MEDIUM_FLUSH, sd_flush) PONER(shutdown, FN_MEDIUM_SHUTDOWN, sd_stop)
    return sd_ready = fatMount("sd", &u.d, 0, SD_PAGINAS, SD_PAGINA);
}
bool dnd_gc_mount(int device) { return device == 2 && dnd_wii_sd_mount(); }
bool dnd_gc_mount_volume(const DndMountConfiguration *request, DndMountConfiguration *effective) {
    if (request->device != 2 || !dnd_wii_sd_mount()) return false;
    if (effective != request) *effective = *request;
    return true;
}
int dnd_gc_storage_presence(int device) { return device == 2 && sd_ready ? 1 : -5; }
int dnd_gc_storage_mounted_media(int device) { return device == 2 ? DND_STORAGE_MEDIA_SD : DND_STORAGE_MEDIA_NONE; }
void dnd_gc_storage_invalidate(int device) { (void)device; }
bool dnd_gc_storage_unmount(int device) { if (device != 2 || !sd_ready) return false; fatUnmount("sd:"); sd_ready = false; return true; }
void dnd_gc_unmount(int device) { (void)dnd_gc_storage_unmount(device); }
int dnd_gc_select_gcloader_disc_image(const char *path) { (void)path; return -5; }
bool dnd_gc_card_mount(int device, const char *game, const char *company) { (void)device; (void)game; (void)company; return false; }
bool dnd_gc_card_current(int device) { (void)device; return false; }
int dnd_gc_card_read_serials(int device, int fields, unsigned char output[20]) { (void)device; (void)fields; (void)output; return -5; }
int dnd_gc_card_metadata(int device, const char *name, bool metadata, bool banner, bool icon) { (void)device; (void)name; (void)metadata; (void)banner; (void)icon; return -5; }
int dnd_gc_card_read(int device, const char *name, void *data, int capacity) { (void)device; (void)name; (void)data; (void)capacity; return -5; }
int dnd_gc_card_write_save(int device, const char *name, const void *data, int length, bool metadata, bool banner, bool icon) { (void)device; (void)name; (void)data; (void)length; (void)metadata; (void)banner; (void)icon; return -5; }
int dnd_gc_card_recover(int device) { (void)device; return -5; }
int dnd_gc_card_delete(int device, const char *name) { (void)device; (void)name; return -5; }
int dnd_gc_card_entries(int device, char names[127][33]) { (void)device; (void)names; return -5; }
int dnd_gc_contiguous_extents(int device, const char *path, unsigned *extents) { (void)device; (void)path; (void)extents; return -5; }
