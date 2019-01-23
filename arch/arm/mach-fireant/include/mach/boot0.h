/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Special initialization for FireAnt SoC
 * - Establishes early TTB mapping
 */


#if defined(CONFIG_ARMV8_PTE_ROM)
.extern early_mmu_setup
.extern get_tcr

	/* Call get_tcr() */
	mov     x2, #0x0
	mov     x1, #0x0
	/* Get currentel */
	mrs     x0, currentel
	lsr	w0, w0, #2
	bl	get_tcr

	/* Save return to x1 (2nd arg) */
	mov	x1, x0

	/* Get currentel */
	mrs     x0, currentel
	lsr	w0, w0, #2

	bl	early_mmu_setup
#endif

	b	reset

