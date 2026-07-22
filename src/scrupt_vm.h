#ifndef SCRUPT_VM_H
#define SCRUPT_VM_H

#include "scrupt_types.h"

/* ---- VM lifecycle ---- */
void scr_vm_init(scr_vm_t *vm);
void scr_vm_reset(scr_vm_t *vm);
scr_err_t scr_vm_execute(scr_vm_t *vm, const scr_program_t *prog);
scr_err_t scr_vm_execute_steps(scr_vm_t *vm, const scr_program_t *prog,
                               uint32_t max_steps);

/* ---- Parameter table ---- */
void     scr_param_write(uint8_t idx, int32_t value);
int32_t  scr_param_read(uint8_t idx);

/* ---- Debug ---- */
const char *scr_err_str(scr_err_t err);

/* ---- Flag helpers (for SVC handlers) ---- */
void scr_set_zf(scr_vm_t *vm, int z);
void scr_set_cf(scr_vm_t *vm, int c);
void scr_set_sf(scr_vm_t *vm, int s);
void scr_set_of(scr_vm_t *vm, int o);
int  scr_get_zf(const scr_vm_t *vm);
int  scr_get_cf(const scr_vm_t *vm);
int  scr_get_sf(const scr_vm_t *vm);
int  scr_get_of(const scr_vm_t *vm);

#endif /* SCRUPT_VM_H */
