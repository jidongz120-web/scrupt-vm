#ifndef MWVM_VM_H
#define MWVM_VM_H

#include "mwvm_types.h"

/* ---- VM lifecycle ---- */
void mwvm_vm_init(mwvm_vm_t *vm);
void mwvm_vm_reset(mwvm_vm_t *vm);
mwvm_err_t mwvm_vm_execute(mwvm_vm_t *vm, const mwvm_program_t *prog);
mwvm_err_t mwvm_vm_execute_steps(mwvm_vm_t *vm, const mwvm_program_t *prog,
                               uint32_t max_steps);

/* ---- Parameter table ---- */
void     mwvm_param_write(uint8_t idx, int32_t value);
int32_t  mwvm_param_read(uint8_t idx);

/* ---- Debug ---- */
const char *mwvm_err_str(mwvm_err_t err);

/* ---- Flag helpers (for SVC handlers) ---- */
void mwvm_set_zf(mwvm_vm_t *vm, int z);
void mwvm_set_cf(mwvm_vm_t *vm, int c);
void mwvm_set_sf(mwvm_vm_t *vm, int s);
void mwvm_set_of(mwvm_vm_t *vm, int o);
int  mwvm_get_zf(const mwvm_vm_t *vm);
int  mwvm_get_cf(const mwvm_vm_t *vm);
int  mwvm_get_sf(const mwvm_vm_t *vm);
int  mwvm_get_of(const mwvm_vm_t *vm);

#endif /* MWVM_VM_H */
