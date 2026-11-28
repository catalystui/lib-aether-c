#include "athdvlib.native.hpp"
#include "athdvlib.linux.hpp"
#include <dirent.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>

static void athdv_attribute(const char* root, const char* name, ATHDVLIB_NATIVE_TEXT* field) {
    char path[PATH_MAX];
    field->value[0] = 0;
    if (!athdv_join(path, sizeof(path), root, name)) { field->status = catalyst::STATUS_CODE_ERROR_BUFFER_OVERFLOW; return; }
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { field->status = athdv_errno(errno); return; }
    catalyst::NUINT used = 0;
    field->status = catalyst::STATUS_CODE_SUCCESS;
    while (used < sizeof(field->value)) {
        ssize_t got = read(fd, field->value + used, sizeof(field->value) - used);
        if (got < 0) { field->status = athdv_errno(errno); break; }
        if (got == 0) break;
        used += (catalyst::NUINT) got;
    }
    if (close(fd) != 0 && field->status == catalyst::STATUS_CODE_SUCCESS) field->status = athdv_errno(errno);
    if (field->status != catalyst::STATUS_CODE_SUCCESS) return;
    if (used == sizeof(field->value)) { field->status = catalyst::STATUS_CODE_ERROR_BUFFER_OVERFLOW; return; }
    while (used && (field->value[used - 1] == '\n' || field->value[used - 1] == '\r')) --used;
    field->value[used] = 0;
    if (used == 0) { field->status = catalyst::STATUS_CODE_ERROR_NOT_FOUND; return; }
    for (catalyst::NUINT j = 0; j < used; ++j) {
        if (field->value[j] == 0) { field->status = catalyst::STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
    }
    CATALYST_NUINT length;
    CATALYST_RESULT r = catte_utf8_length((CATALYST_UTF8) field->value, &length);
    field->status = r.status;
}

/* Decode only the hexadecimal digits used by sysfs identity and capability fields. */
static catalyst::BOOL athdv_hex_digit(char character, catalyst::BYTE* digit) {
    if (character >= '0' && character <= '9') *digit = (catalyst::BYTE) (character - '0');
    else if (character >= 'a' && character <= 'f') *digit = (catalyst::BYTE) (character - 'a' + 10);
    else if (character >= 'A' && character <= 'F') *digit = (catalyst::BYTE) (character - 'A' + 10);
    else return catalyst::FALSE;
    return catalyst::TRUE;
}

/* The Linux event-type mask covers EV_MAX == 0x1f. Reject malformed or
 * unrepresentable values before shifting into the native 32-bit field. */
static catalyst::BOOL athdv_event_mask(const char* text, catalyst::UINT* mask) {
    *mask = 0;
    if (!*text) return catalyst::FALSE;
    while (*text) {
        catalyst::BYTE digit;
        if (!athdv_hex_digit(*text++, &digit) || *mask > ((catalyst::UINT) CATALYST_UINT_MAX >> 4)) return catalyst::FALSE;
        *mask = (catalyst::UINT) ((*mask << 4) | digit);
    }
    return catalyst::TRUE;
}

/* Validate hexadecimal ID fields without assuming a native integer width. */
static const char* athdv_hex_id(const ATHDVLIB_NATIVE_TEXT* field) {
    const char* text = (const char*) field->value;
    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text += 2;
    for (catalyst::BYTE j = 0; j < 4; ++j) {
        catalyst::BYTE digit;
        if (!athdv_hex_digit(text[j], &digit)) return 0;
    }
    if (text[4] != 0) return 0;
    return text;
}

/* DRM connector EDID is a binary sysfs attribute. Read to EOF; never trim bytes. */
static void athdv_linux_display(ATHDVLIB_DEVICE* device) {
    athdv_display_init(&device->display);
    device->capability_status = CATALYST_STATUS_CODE_SUCCESS;
    device->output = CATALYST_TRUE;
    const char* name = athdv_basename((const char*) device->identity);
    catalyst::NUINT length = athdv_native_extent(name);
    device->descriptor.status = CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    if (length < sizeof(device->descriptor.value)) {
        catmm_copy(device->descriptor.value, name, length + 1);
        device->descriptor.status = CATALYST_STATUS_CODE_SUCCESS;
    }
    char path[PATH_MAX];
    if (!athdv_join(path, sizeof(path), (const char*) device->identity, "edid")) {
        device->display.edid_status = CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW; return;
    }
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) { device->display.edid_status = athdv_errno(errno); return; }
    /* The base block plus up to 255 extensions occupy at most 32768 bytes. */
    CATALYST_BYTE bytes[32769];
    catalyst::NUINT used = 0;
    catalyst::STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    while (used < sizeof(bytes)) {
        ssize_t got = read(fd, bytes + used, sizeof(bytes) - used);
        if (got < 0) { status = athdv_errno(errno); break; }
        if (!got) break;
        used += (catalyst::NUINT) got;
    }
    if (close(fd) != 0 && status == CATALYST_STATUS_CODE_SUCCESS) status = athdv_errno(errno);
    if (status == CATALYST_STATUS_CODE_SUCCESS)
        status = used == sizeof(bytes) ? CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW :
            athdv_display_copy_edid(&device->display, bytes, used);
    device->display.edid_status = status;
}

static void athdv_linux_hwid(ATHDVLIB_DEVICE* d) {
    const char* root = (const char*) d->identity;
    ATHDVLIB_NATIVE_TEXT vendor, product, bus, modalias;
    athdv_attribute(root, "device/id/vendor", &vendor);
    athdv_attribute(root, "device/id/product", &product);
    athdv_attribute(root, "device/id/bustype", &bus);
    athdv_attribute(root, "device/modalias", &modalias);
    const ATHDVLIB_NATIVE_TEXT* fields[] = { &vendor, &product, &bus, &modalias };
    for (catalyst::BYTE j = 0; j < 4; ++j) {
        if (fields[j]->status != CATALYST_STATUS_CODE_SUCCESS && fields[j]->status != CATALYST_STATUS_CODE_ERROR_NOT_FOUND) {
            d->hwid_status = fields[j]->status; return;
        }
    }
    bool model = vendor.status == CATALYST_STATUS_CODE_SUCCESS && product.status == CATALYST_STATUS_CODE_SUCCESS &&
        bus.status == CATALYST_STATUS_CODE_SUCCESS;
    bool alias = modalias.status == CATALYST_STATUS_CODE_SUCCESS;
    if (!model && !alias) return;
    const char* vid = 0; const char* pid = 0; const char* bid = 0;
    if (model) {
        vid = athdv_hex_id(&vendor); pid = athdv_hex_id(&product); bid = athdv_hex_id(&bus);
        if (!vid || !pid || !bid) { d->hwid_status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT; return; }
    }
    d->hwid_status = athdv_native_hwid_alloc(d, (model ? 1 : 0) + (alias ? 1 : 0));
    if (d->hwid_status != CATALYST_STATUS_CODE_SUCCESS) return;
    d->hwid_scheme = (CATALYST_ASCII) (model ? "linux-input" : "linux-modalias");
    if (model) {
        char* value = (char*) d->hwids[0].value; catalyst::NUINT used = 0;
        if (!athdv_append(value, sizeof(d->hwids[0].value), &used, bid) ||
            !athdv_append(value, sizeof(d->hwids[0].value), &used, ":") ||
            !athdv_append(value, sizeof(d->hwids[0].value), &used, vid) ||
            !athdv_append(value, sizeof(d->hwids[0].value), &used, ":") ||
            !athdv_append(value, sizeof(d->hwids[0].value), &used, pid)) {
            d->hwid_status = CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW; return;
        }
        for (char* p = value; *p; ++p) if (*p >= 'a' && *p <= 'f') *p = (char) (*p - 'a' + 'A');
        d->hwids[0].status = CATALYST_STATUS_CODE_SUCCESS; ++d->hwid_count;
    }
    if (alias) d->hwids[d->hwid_count++] = modalias;
}

static void athdv_linux_input(ATHDVLIB_DEVICE* d) {
    const char* root = (const char*) d->identity;
    athdv_attribute(root, "device/name", &d->descriptor);
    const char* keys[] = { "device/capabilities/ev", "device/capabilities/key", "device/capabilities/rel",
        "device/capabilities/abs", "device/properties" };
    const char* schemes[] = { "linux-evdev-ev", "linux-evdev-key", "linux-evdev-rel", "linux-evdev-abs", "linux-evdev-prop" };
    for (catalyst::BYTE j = 0; j < 5; ++j) {
        ATHDVLIB_NATIVE_TEXT* field = &d->masks[j];
        athdv_attribute(root, keys[j], field);
        catalyst::NUINT extent = field->status == CATALYST_STATUS_CODE_SUCCESS ? athdv_extent(field->value) + 1 : 0;
        athdv_capability_add(d, schemes[j], field->status, field->value, extent);
    }
    d->capability_status = d->masks[0].status;
    if (d->capability_status == CATALYST_STATUS_CODE_SUCCESS) {
        catalyst::UINT mask;
        if (!athdv_event_mask((const char*) d->masks[0].value, &mask)) d->capability_status = CATALYST_STATUS_CODE_ERROR_MALFORMED_INPUT;
        else {
            d->input = (mask & (((catalyst::UINT) 1 << EV_KEY) | ((catalyst::UINT) 1 << EV_ABS) | ((catalyst::UINT) 1 << EV_REL) | ((catalyst::UINT) 1 << EV_SW) | ((catalyst::UINT) 1 << EV_MSC))) ? CATALYST_TRUE : CATALYST_FALSE;
            d->output = (mask & (((catalyst::UINT) 1 << EV_LED) | ((catalyst::UINT) 1 << EV_SND) | ((catalyst::UINT) 1 << EV_FF))) ? CATALYST_TRUE : CATALYST_FALSE;
        }
    }
    athdv_linux_hwid(d);
}

static catalyst::STATUS_CODE athdv_linux_scan(ATHDVLIB_DEVICES* devices, const char* root, bool display) {
    DIR* dir = opendir(root);
    if (!dir) return errno == ENOENT ? CATALYST_STATUS_CODE_SUCCESS : athdv_errno(errno);
    catalyst::STATUS_CODE status = CATALYST_STATUS_CODE_SUCCESS;
    for (;;) {
        errno = 0;
        struct dirent* entry = readdir(dir);
        if (!entry) { if (errno) status = athdv_errno(errno); break; }
        if (entry->d_name[0] == '.' || (!display && !athdv_event_name(entry->d_name))) continue;
        char path[PATH_MAX], resolved[PATH_MAX];
        if (!athdv_join(path, sizeof(path), root, entry->d_name)) { status = CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW; break; }
        status = athdv_resolve(path, resolved, sizeof(resolved));
        if (status == CATALYST_STATUS_CODE_ERROR_NOT_FOUND) { status = CATALYST_STATUS_CODE_SUCCESS; continue; }
        if (status != CATALYST_STATUS_CODE_SUCCESS) break;
        if (display) {
            ATHDVLIB_NATIVE_TEXT connected;
            athdv_attribute(resolved, "status", &connected);
            if (connected.status != CATALYST_STATUS_CODE_SUCCESS || !athdv_native_equal((const char*) connected.value, "connected")) continue;
        }
        catalyst::NUINT length = 0;
        catalyst::RESULT r = catte_utf8_length((CATALYST_UTF8) resolved, &length);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) { status = r.status; break; }
        status = athdv_discovery_add(devices, "linux-sysfs", resolved, athdv_native_extent(resolved) + 1);
        if (status != CATALYST_STATUS_CODE_SUCCESS) break;
    }
    if (closedir(dir) != 0 && status == CATALYST_STATUS_CODE_SUCCESS) status = athdv_errno(errno);
    return status;
}

catalyst::STATUS_CODE athdv_native_discover(ATHDVLIB_DEVICES* devices) {
    if (access("/sys/devices", F_OK) != 0 || access("/proc/self/fd", X_OK) != 0) return athdv_errno(errno);
    catalyst::STATUS_CODE status = athdv_linux_scan(devices, "/sys/class/input", false);
    return status == CATALYST_STATUS_CODE_SUCCESS ? athdv_linux_scan(devices, "/sys/class/drm", true) : status;
}

static catalyst::STATUS_CODE athdv_linux_char_path(const char* node, char* path, catalyst::NUINT capacity) {
    struct stat info;
    if (stat(node, &info) != 0) return athdv_errno(errno);
    if (!S_ISCHR(info.st_mode)) return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    catalyst::NUINT used = 0;
    if (!athdv_append(path, capacity, &used, "/sys/dev/char/") ||
        !athdv_append_number(path, capacity, &used, (catalyst::UINT) major(info.st_rdev)) ||
        !athdv_append(path, capacity, &used, ":") ||
        !athdv_append_number(path, capacity, &used, (catalyst::UINT) minor(info.st_rdev)))
        return CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    return CATALYST_STATUS_CODE_SUCCESS;
}

catalyst::STATUS_CODE athdv_native_resolve(const ATHDVLIB_REFERENCE* ref, ATHDVLIB_DEVICE* d) {
    bool evdev = athdv_scheme(ref->scheme, "linux-evdev") != CATALYST_FALSE;
    if (!evdev && !athdv_scheme(ref->scheme, "linux-sysfs")) return CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED;
    catalyst::STATUS_CODE status = athdv_reference_text(ref);
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    const char* path = (const char*) ref->data;
    char native[PATH_MAX], resolved[PATH_MAX];
    if (evdev) {
        status = athdv_linux_char_path(path, native, sizeof(native));
        if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
        path = native;
    }
    status = athdv_resolve(path, resolved, sizeof(resolved));
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    const char* name = athdv_basename(resolved);
    bool input = athdv_event_name(name) != CATALYST_FALSE;
    if (evdev && !input) return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    char alias[PATH_MAX], verified[PATH_MAX];
    if (!athdv_join(alias, sizeof(alias), input ? "/sys/class/input" : "/sys/class/drm", name))
        return CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    status = athdv_resolve(alias, verified, sizeof(verified));
    if (status != CATALYST_STATUS_CODE_SUCCESS) return status;
    if (!athdv_native_equal(resolved, verified)) return CATALYST_STATUS_CODE_ERROR_SYSTEM_NOT_SUPPORTED;
    if (!input) {
        ATHDVLIB_NATIVE_TEXT connected;
        athdv_attribute(resolved, "status", &connected);
        if (connected.status != CATALYST_STATUS_CODE_SUCCESS) return connected.status;
        if (!athdv_native_equal((const char*) connected.value, "connected")) return CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    }
    catalyst::NUINT length = athdv_native_extent(resolved);
    if (length >= sizeof(d->identity)) return CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
    catmm_copy(d->identity, resolved, length + 1);
    catalyst::NUINT units;
    catalyst::RESULT valid = catte_utf8_length(d->identity, &units);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(valid.status)) return valid.status;
    d->scheme = (CATALYST_ASCII) "linux-sysfs";
    athdv_reference_add_text(d, "linux-sysfs", d->identity);
    if (input) {
        if (athdv_join((char*) d->evdev_path, sizeof(d->evdev_path), "/dev/input", name) &&
            athdv_linux_char_path((const char*) d->evdev_path, native, sizeof(native)) == CATALYST_STATUS_CODE_SUCCESS &&
            athdv_resolve(native, verified, sizeof(verified)) == CATALYST_STATUS_CODE_SUCCESS &&
            athdv_native_equal(resolved, verified))
            athdv_reference_add_text(d, "linux-evdev", d->evdev_path);
        athdv_linux_input(d);
    } else athdv_linux_display(d);
    return CATALYST_STATUS_CODE_SUCCESS;
}
