#ifndef VMM_H
#define VMM_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <wchar.h>

typedef uint8_t  vmm_byte;
typedef uint16_t vmm_word;
typedef uint32_t vmm_dword;
typedef uint64_t vmm_qword;
typedef uint64_t vmm_addr;

#ifndef VMM_ADDRESS_MODE
    #define VMM_ADDRESS_MODE (16)
#endif

#if (VMM_ADDRESS_MODE+0) == (8)
    #define VMM_MEM_END (0xffu)
#elif (VMM_ADDRESS_MODE+0) == (16)
    #define VMM_MEM_END (0xffffu)
#elif  (VMM_ADDRESS_MODE+0) == (32)
    #define VMM_MEM_END (0xffffffffu)
#elif (VMM_ADDRESS_MODE+0) == (64)
    #define VMM_MEM_END (0xffffffffffffffffull)
#else
    #error "vmm: invalid address mode"
#endif

#ifdef __cplusplus
extern "C" {
#endif
extern bool vmm_alloc_ram(size_t size);
extern bool vmm_alloc_rom(size_t size);

extern bool vmm_insert_rom(const char *rom_path);
extern bool vmm_insert_rom_w(const wchar_t *rom_path);
extern size_t vmm_load_rom(size_t count, vmm_addr dst_offset, vmm_addr arr_offset);
extern size_t vmm_load_rom_from_array(const vmm_byte *arr, size_t size, size_t count, vmm_addr dst_offset, vmm_addr arr_offset);

extern void vmm_remove_rom(void);

extern void vmm_free_ram(void);
extern void vmm_free_rom(void);
extern void vmm_free_all(void);

extern size_t vmm_get_ram_size(void);
extern size_t vmm_get_rom_size(void);

extern void vmm_write(vmm_addr addr, vmm_byte value);
extern vmm_byte vmm_read(vmm_addr addr);
#ifdef __cplusplus
}
#endif

#endif
#if (defined(VMM_IMPLEMENTATION) || defined(VGLIN_IMPLEMENTATION)) && !defined(VMM_IMPLEMENTATION_INCLUDED)
#define VMM_IMPLEMENTATION_INCLUDED (1)

#include <stdio.h>

struct vmm_state {
    struct {
        vmm_byte *arr;
        size_t size;
    } ram;

    struct {
        vmm_byte *arr;
        size_t size;
        vmm_addr base;
    } rom;

    FILE *file;
    size_t fsize;
} _vmm = {0};

static bool _vmm_read_fsize(void) {
    fseek(_vmm.file, 0, SEEK_END);
    if (!(_vmm.fsize = (size_t)ftell(_vmm.file))) {
        vmm_remove_rom();
        return false;
    }
    fseek(_vmm.file, 0, SEEK_SET);

    return true;
}

bool vmm_alloc_ram(size_t size) {
    if (!size || (_vmm.rom.arr && size > _vmm.rom.base)) return false;

    vmm_byte *new_ram;
    if ((new_ram = (vmm_byte*)malloc(size))) {
        if (_vmm.ram.arr) free(_vmm.ram.arr);

        _vmm.ram.arr = new_ram;
        memset(_vmm.ram.arr, 0, size);
        _vmm.ram.size = size;

        return true;
    } return false;
}
bool vmm_alloc_rom(size_t size) {
    if (!size || (_vmm.ram.arr && (VMM_MEM_END - size) + 1 < _vmm.ram.size)) return false;

    vmm_byte *new_rom;
    if ((new_rom = (vmm_byte*)malloc(size))) {
        if (_vmm.rom.arr) free(_vmm.rom.arr);

        _vmm.rom.arr = new_rom;
        memset(_vmm.rom.arr, 0, size);
        _vmm.rom.size = size;
        _vmm.rom.base = (VMM_MEM_END - size) + 1;

        return true;
    } return false;
}

bool vmm_insert_rom(const char *rom_path) {
    if (!rom_path) return false;

    if (_vmm.file) vmm_remove_rom();

    if (!(_vmm.file = fopen(rom_path, "rb"))) return false;
    return _vmm_read_fsize();
}
bool vmm_insert_rom_w(const wchar_t *rom_path) {
    if (!rom_path) return false;

    if (_vmm.file) vmm_remove_rom();

#ifdef _WIN32
    if (!(_vmm.file = _wfopen(rom_path, L"rb"))) return false;
    return _vmm_read_fsize();
#else
    return false;
#endif
}
size_t vmm_load_rom(size_t count, vmm_addr dst_offset, vmm_addr src_offset) {
    if (!_vmm.file || !_vmm.rom.arr || dst_offset >= _vmm.rom.size || src_offset >= _vmm.fsize) return 0;

    if (count > _vmm.fsize - src_offset) count = _vmm.fsize - src_offset;
    if (count > _vmm.rom.size - dst_offset) count = _vmm.rom.size - dst_offset;

    fseek(_vmm.file, src_offset, SEEK_SET);
    fread(&_vmm.rom.arr[dst_offset], 1, count, _vmm.file);

    return count;
}
size_t vmm_load_rom_from_array(const vmm_byte *arr, size_t size, size_t count, vmm_addr dst_offset, vmm_addr src_offset) {
    if (!arr || !size || !count || !_vmm.rom.arr || dst_offset >= _vmm.rom.size || src_offset >= size) return 0;

    if (count > size - src_offset) count = size - src_offset;
    if (count > _vmm.rom.size - dst_offset) count = _vmm.rom.size - dst_offset;

    memcpy(&_vmm.rom.arr[dst_offset], &arr[src_offset], count);

    return count;
}

void vmm_remove_rom(void) {
    if (_vmm.file) {
        fclose(_vmm.file);
        _vmm.file = NULL;
        _vmm.fsize = 0;
    }
}

void vmm_free_ram(void) {
    if (_vmm.ram.arr) {
        free(_vmm.ram.arr);
        memset(&_vmm.ram, 0, sizeof(_vmm.ram));
    }
}
void vmm_free_rom(void) {
    if (_vmm.rom.arr) {
        free(_vmm.rom.arr);
        memset(&_vmm.rom, 0, sizeof(_vmm.rom));
    }
}
void vmm_free_all(void) {
    if (_vmm.file) vmm_remove_rom();
    vmm_free_ram();
    vmm_free_rom();
}

size_t vmm_get_ram_size(void) { return _vmm.ram.size; }
size_t vmm_get_rom_size(void) { return _vmm.rom.size; }

inline void vmm_write(vmm_addr addr, vmm_byte value) {
    addr &= VMM_MEM_END;
    if (addr < _vmm.ram.size) _vmm.ram.arr[addr] = value;
}

inline vmm_byte vmm_read(vmm_addr addr) {
    addr &= VMM_MEM_END;
    if (addr < _vmm.ram.size) return _vmm.ram.arr[addr];
    else if (_vmm.rom.base <= addr) return _vmm.rom.arr[addr - _vmm.rom.base];
    else return 0;
}

#endif