#ifndef VMM_H
#define VMM_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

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

extern size_t vmm_load_rom_from_array(const vmm_byte *arr, size_t size, vmm_addr offset);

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
} _vmm = {0};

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

size_t vmm_load_rom_from_array(const vmm_byte *arr, size_t size, vmm_addr offset) {
    if (!arr || !_vmm.rom.arr || offset >= _vmm.rom.size) return 0;

    if ((size + offset) > _vmm.rom.size) size = _vmm.rom.size - offset;
    memcpy(&_vmm.rom.arr[offset], arr, size);

    return size;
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