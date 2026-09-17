#include "inc/fs.h"
#include "inc/errors.h"
#include "inc/kstr.h"

typedef struct {
    const char* name;
    fs_mount_fn mount;
} fs_driver_t;

static fs_driver_t drivers[FS_MAX_DRIVERS];
static unsigned ndrivers = 0;

int fs_driver_register(const char* name, fs_mount_fn mount_fn) {
    if (ndrivers >= FS_MAX_DRIVERS || !name || !mount_fn) return ERR_BUSY;
    drivers[ndrivers].name  = name;
    drivers[ndrivers].mount = mount_fn;
    ndrivers++;
    return ERR_OK;
}

int fs_mount(const char* name, block_device_t* part, fs_t* out) {
    if (!name || !part || !out) return ERR_INVAL;
    for (unsigned i = 0; i < ndrivers; i++) {
        if (!k_strcmp(drivers[i].name, name)) {
            k_memset(out, 0, sizeof(*out));
            k_strncpy(out->name, name, FS_NAME_MAX);
            out->part = part;
            return drivers[i].mount(out, part);
        }
    }
    return ERR_NOTFOUND;
}

int fs_read_blocks(fs_t* fs, uint64_t sector, uint32_t count, void* buf) {
    if (!fs || !fs->part) return ERR_INVAL;
    return dbus_read(fs->part, sector, count, buf);
}

int fs_read_bytes(fs_t* fs, uint64_t off, void* buf, uint32_t n) {
    if (!fs || !fs->part) return ERR_INVAL;
    uint8_t* dst = (uint8_t*)buf;
    uint8_t tmp[512];

    while (n > 0) {
        uint32_t sec_off = (uint32_t)(off & 0x1FF);
        uint64_t sec     = off >> 9;
        uint32_t take    = 512 - sec_off;
        if (take > n) take = n;

        int rc = dbus_read(fs->part, sec, 1, tmp);
        if (rc) return rc;

        k_memcpy(dst, tmp + sec_off, take);
        off += take;
        dst += take;
        n   -= take;
    }
    return ERR_OK;
}