#include "athdvlib.native.hpp"

catalyst::STATUS_CODE athdv_discovery_add(ATHDVLIB_DEVICES* devices, const char* scheme, CATMMLIB_POINTER data, catalyst::NUINT size) {
    for (catalyst::NUINT j = 0; j < devices->count; ++j) {
        const ATHDVLIB_REFERENCE* ref = &devices->data[j];
        if (athdv_scheme(ref->scheme, scheme) && ref->size == size && catmm_compare(ref->data, data, size) == 0)
            return CATALYST_STATUS_CODE_SUCCESS;
    }
    if (devices->count == devices->capacity) {
        catalyst::NUINT maximum = CATALYST_NUINT_MAX / sizeof(ATHDVLIB_REFERENCE);
        if (devices->capacity == maximum) return CATALYST_STATUS_CODE_ERROR_BUFFER_OVERFLOW;
        catalyst::NUINT next = devices->capacity == 0 ? 1 :
            (devices->capacity > maximum / 2 ? maximum : devices->capacity * 2);
        CATMMLIB_POINTERW memory = devices->data;
        catalyst::RESULT r = catmm_realloc(&memory, next * sizeof(ATHDVLIB_REFERENCE));
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return r.status;
        devices->data = (ATHDVLIB_REFERENCE*) memory; devices->capacity = next;
    }
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT r = catmm_alloc(&memory, size);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return r.status;
    catmm_copy(memory, data, size);
    ATHDVLIB_REFERENCE* ref = &devices->data[devices->count++];
    ref->scheme = (CATALYST_ASCII) scheme; ref->data = memory; ref->size = size;
    return CATALYST_STATUS_CODE_SUCCESS;
}

CATALYST_RESULT athdv_devices_enumerate(ATHDVLIB_DEVICES** devices) {
    *devices = 0;
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT r = catmm_alloc(&memory, sizeof(ATHDVLIB_DEVICES));
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x01, 0x01, r.detail);
    ATHDVLIB_DEVICES* list = (ATHDVLIB_DEVICES*) memory;
    catmm_fill(list, 0, sizeof(*list));
    catalyst::STATUS_CODE status = athdv_native_discover(list);
    if (status != CATALYST_STATUS_CODE_SUCCESS) {
        r = athdv_devices_free(list);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x01, 0x02, r.detail);
        return catalyst::RESULT(status, 0x01, 0x03, 0);
    }
    *devices = list;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x01, 0x04, 0);
}

CATALYST_RESULT athdv_devices_free(ATHDVLIB_DEVICES* devices) {
    while (devices->count) {
        catalyst::RESULT r = catmm_free((CATMMLIB_POINTERW) devices->data[devices->count - 1].data);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x02, 0x01, r.detail);
        --devices->count;
    }
    if (devices->data) {
        catalyst::RESULT r = catmm_free(devices->data);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x02, 0x02, r.detail);
        devices->data = 0; devices->capacity = 0;
    }
    catalyst::RESULT r = catmm_free(devices);
    return catalyst::RESULT(r.status, 0x02, 0x03, r.detail);
}

CATALYST_NUINT athdv_devices_get_count(const ATHDVLIB_DEVICES* devices) { return devices->count; }

void athdv_devices_get(const ATHDVLIB_DEVICES* devices, CATALYST_NUINT index, ATHDVLIB_REFERENCE* reference) {
    *reference = devices->data[index];
}

CATALYST_RESULT athdv_device_resolve(const ATHDVLIB_REFERENCE* reference, ATHDVLIB_DEVICE** device) {
    *device = 0;
    CATMMLIB_POINTERW memory = 0;
    catalyst::RESULT r = catmm_alloc(&memory, sizeof(ATHDVLIB_DEVICE));
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x03, 0x01, r.detail);
    ATHDVLIB_DEVICE* d = (ATHDVLIB_DEVICE*) memory;
    catmm_fill(d, 0, sizeof(*d));
    d->serial.status = d->manufacturer.status = d->product.status =
        d->descriptor.status = d->revision.status = CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    d->capability_status = CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED;
    d->hwid_status = CATALYST_STATUS_CODE_SUCCESS;
#if CATALYST_SUPPORTS_16BIT
    d->usage_status = CATALYST_STATUS_CODE_ERROR_NOT_IMPLEMENTED;
#endif
    catalyst::STATUS_CODE status = athdv_native_resolve(reference, d);
    if (status != CATALYST_STATUS_CODE_SUCCESS) {
        r = athdv_device_free(d);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x03, 0x02, r.detail);
        return catalyst::RESULT(status, 0x03, 0x03, 0);
    }
    athdv_capability_add(d, "input", d->capability_status, &d->input, sizeof(d->input));
    athdv_capability_add(d, "output", d->capability_status, &d->output, sizeof(d->output));
    if (d->display.present) {
        athdv_capability_add(d, "display", CATALYST_STATUS_CODE_SUCCESS, 0, 0);
        athdv_capability_add(d, "display-edid", d->display.edid_status, d->display.bytes, d->display.size);
    }
    *device = d;
    return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x03, 0x04, 0);
}

CATALYST_RESULT athdv_device_free(ATHDVLIB_DEVICE* device) {
    if (device->hwids) {
        catalyst::RESULT r = catmm_free(device->hwids);
        if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x04, 0x01, r.detail);
        device->hwids = 0; device->hwid_count = 0;
    }
    catalyst::RESULT r = athdv_display_release(&device->display);
    if (!CATALYST_STATUS_CODE_IS_SUCCESS(r.status)) return catalyst::RESULT(r.status, 0x04, 0x02, r.detail);
    r = catmm_free(device);
    return catalyst::RESULT(r.status, 0x04, 0x03, r.detail);
}

void athdv_device_get_identifier(const ATHDVLIB_DEVICE* device, ATHDVLIB_IDENTIFIER* identifier) {
    identifier->scheme = device->scheme; identifier->value = device->identity;
}

CATALYST_RESULT athdv_device_get_reference(const ATHDVLIB_DEVICE* device, CATALYST_ASCII scheme, ATHDVLIB_REFERENCE* reference) {
    reference->scheme = 0; reference->data = 0; reference->size = 0;
    for (catalyst::NUINT j = 0; j < device->reference_count; ++j) {
        if (athdv_equal((const CATALYST_BYTE*) scheme, (const CATALYST_BYTE*) device->references[j].scheme)) {
            *reference = device->references[j];
            return catalyst::RESULT(CATALYST_STATUS_CODE_SUCCESS, 0x05, 0x01, 0);
        }
    }
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x05, 0x02, 0);
}

static void athdv_text_view(const ATHDVLIB_NATIVE_TEXT* field, ATHDVLIB_TEXT* view) {
    view->status = field->status;
    view->value = field->status == CATALYST_STATUS_CODE_SUCCESS ? field->value : 0;
}

void athdv_device_get_metadata(const ATHDVLIB_DEVICE* device, ATHDVLIB_METADATA* metadata) {
    athdv_text_view(&device->serial, &metadata->serial);
    athdv_text_view(&device->manufacturer, &metadata->manufacturer);
    athdv_text_view(&device->product, &metadata->product);
    athdv_text_view(&device->descriptor, &metadata->descriptor);
    athdv_text_view(&device->revision, &metadata->revision);
    metadata->hwid_status = device->hwid_status;
    metadata->hwid_count = device->hwid_status == CATALYST_STATUS_CODE_SUCCESS ? device->hwid_count : 0;
}

void athdv_device_get_hwid(const ATHDVLIB_DEVICE* device, CATALYST_NUINT index, ATHDVLIB_IDENTIFIER* hwid) {
    hwid->scheme = device->hwid_scheme; hwid->value = device->hwids[index].value;
#if TARGET_PLATFORM_LINUX
    if (index && device->hwid_count == 2) hwid->scheme = (CATALYST_ASCII) "linux-modalias";
#endif
}

void athdv_device_get_capabilities(const ATHDVLIB_DEVICE* device, const ATHDVLIB_CAPABILITY** capabilities, CATALYST_NUINT* count) {
    *capabilities = device->capabilities; *count = device->capability_count;
}

CATALYST_RESULT athdv_device_get_capability(const ATHDVLIB_DEVICE* device, CATALYST_ASCII scheme, ATHDVLIB_CAPABILITY* capability) {
    capability->scheme = 0; capability->status = CATALYST_STATUS_CODE_ERROR_NOT_FOUND;
    capability->data = 0; capability->size = 0;
    for (catalyst::NUINT j = 0; j < device->capability_count; ++j) {
        const ATHDVLIB_CAPABILITY* cap = &device->capabilities[j];
        if (!athdv_equal((const CATALYST_BYTE*) cap->scheme, (const CATALYST_BYTE*) scheme)) continue;
        *capability = *cap;
        return catalyst::RESULT(cap->status, 0x06, 0x01, 0);
    }
    return catalyst::RESULT(CATALYST_STATUS_CODE_ERROR_NOT_FOUND, 0x06, 0x02, 0);
}
