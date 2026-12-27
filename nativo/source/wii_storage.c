/* Archivos en la tarjeta SD de Wii, con libfat. Reemplaza los lectores de GameCube, que en Wii no existen. */
#include "dnd_managed.h"
#include "dnd_storage.h"
#include <fat.h>
#include <sdcard/wiisd_io.h>

static bool sd_ready;
bool dnd_wii_sd_mount(void) {
    /* libfat trae 128 KB en paginas del tamano del cluster: con tarjetas comunes son 4 paginas de 32 KB, y entre la tabla, la carpeta y el archivo se
       releen todo el tiempo. Con 48 paginas de 16 sectores quedan a mano la tabla y las carpetas. */
    if (!sd_ready) sd_ready = fatMount("sd", &__io_wiisd, 0, 48, 16);
    return sd_ready;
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
