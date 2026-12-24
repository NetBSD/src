/*	$NetBSD: amiga_init.c,v 1.164 2026/12/24 19:44:12 thorpej Exp $	*/

/*
 * Copyright (c) 1994 Michael L. Hitch
 * Copyright (c) 1993 Markus Wild
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *      This product includes software developed by Markus Wild.
 * 4. The name of the author may not be used to endorse or promote products
 *    derived from this software without specific prior written permission
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "opt_amigaccgrf.h"
#include "opt_p5ppc68kboard.h"
#include "opt_devreload.h"
#include "opt_m68k_arch.h"
#include "z3rambd.h"
#include "ser.h"

#include <sys/cdefs.h>
__KERNEL_RCSID(0, "$NetBSD: amiga_init.c,v 1.164 2026/12/24 19:44:12 thorpej Exp $");

#include <sys/param.h>
#include <sys/systm.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/tty.h>
#include <sys/buf.h>
#include <sys/msgbuf.h>
#include <sys/mbuf.h>
#include <sys/protosw.h>
#include <sys/domain.h>
#include <sys/reboot.h>
#include <sys/exec.h>

#include <dev/mm.h>
#include <uvm/uvm_extern.h>

#include <m68k/cacheops.h>
#include <m68k/seglist.h>

#include <machine/pte.h>
#include <machine/cpu.h>
#include <machine/vectors.h>
#include <amiga/amiga/cc.h>
#include <amiga/amiga/cia.h>
#include <amiga/amiga/custom.h>
#include <amiga/amiga/cfdev.h>
#include <amiga/amiga/drcustom.h>
#include <amiga/amiga/gayle.h>
#include <amiga/amiga/memlist.h>
#include <amiga/dev/zbusvar.h>
#include <amiga/dev/z3rambdvar.h>

#define	RELOC_ADDR(v, t) ((t*)((u_int)&(v) + reloff))
#define RELOC(v, t)	*RELOC_ADDR(v, t)

extern u_int	lowram;
extern u_int	Umap;
extern u_long boot_partition;
extern vaddr_t	m68k_uptbase;

#ifdef P5PPC68KBOARD
extern int	p5ppc;
#endif

extern char *esym;

#ifdef GRF_AGA
extern u_long aga_enable;
#endif

#if NSER > 0
extern int serconsole;
#endif 

u_long	noncontig_enable;

/*
 * some addresses used in locore
 */
vaddr_t INTREQRaddr;
vaddr_t INTREQWaddr;

/*
 * these are used by the extended spl?() macros.
 */
volatile unsigned short *amiga_intena_read, *amiga_intena_write;

vaddr_t chipmem_vaddr;
vaddr_t chipmem_start;
vaddr_t chipmem_end;

vaddr_t z2mem_start;		/* XXX */
static vaddr_t z2mem_end;		/* XXX */
int use_z2_mem = 1;			/* XXX */

vaddr_t gayle_pcmcia_vaddr;

u_long boot_fphystart, boot_fphysize, boot_cphysize;
static u_int start_c_nextpa;

static u_long boot_flags;

struct boot_memlist *memlist;

struct cfdev *cfdev;
int ncfdev;

u_long scsi_nosync;
int shift_nosync;

extern paddr_t	msgbufpa;

void  start_c(int, u_int, u_int, u_int, char *, u_int, u_long, u_long, u_int);
void rollcolor(int);
extern void etext(void);
void *start_c_finish(void);

//#define TABLE_DRIVEN_MAPPING

#ifdef TABLE_DRIVEN_MAPPING
#define	PMBM_I_ZTWOMEM		0
#define	PMBM_I_ZBUS		1
#define	PMBM_I_CIA		2
#define	PMBM_I_CHIPMEM		3
#define	PMBM_I_ZTWOROM		4
#define	PMBM_I_PCMCIA		5
#define	PMBM_I_DRACO_STARTZAP	PMBM_I_CHIPMEM
#define	PMBM_I_DRACO_START	6
#define	PMBM_I_DRACO_INTENA	7
#define	PMBM_I_DRACO_INTPEN	8
#define	PMBM_I_DRACO_INTFRC	9
#define	PMBM_I_DRACO_MISC	10
#define	PMBM_I_DRACO_IOCT	11
#define	PMBM_I_DRACO_SUPIO	12
#define	PMBM_I_DRACO_SCSI	13
#ifdef DEBUG_KERNEL_START
#define	PMBM_I_DRACO_BLT	14
#endif
#endif /* TABLE_DRIVEN_MAPPING */

struct pmap_bootmap machine_bootmap[] = {
#ifdef TABLE_DRIVEN_MAPPING
[PMBM_I_ZTWOMEM] = {
	  .pmbm_vaddr_ptr = &ztwomem_vaddr,
	  .pmbm_paddr     = 0,		/* filled in later */
	  .pmbm_size      = 0,		/*     (ditto)     */
	  .pmbm_flags     = 0,
	},

[PMBM_I_ZBUS] = {
	  .pmbm_vaddr_ptr = &zbus_vaddr,
	  .pmbm_size      = 0,		/* filled in later */
	  .pmbm_flags     = PMBM_F_VAONLY,
	},

	/*
	 * On DraCo systems, this entry is patched to reflect the
	 * physical location of the CIAs on those systems.
	 */
[PMBM_I_CIA] = {
	  .pmbm_vaddr_ptr = &cia_vaddr,
	  .pmbm_paddr     = CIABASE,
	  .pmbm_size      = (CIATOP - m68k_trunc_page(CIABASE)),
	  .pmbm_flags     = PMBM_F_CI,
	},

	/*
	 * The ones up to DRACO_START are zapped if we're
	 * on a DraCo.
	 */
[PMBM_I_CHIPMEM] = {
	  .pmbm_vaddr_ptr = &chipmem_vaddr,
	  .pmbm_paddr     = CHIPMEMBASE,
	  .pmbm_size      = (CHIPMEMTOP - CHIPMEMBASE),
	  .pmbm_flags     = PMBM_F_CI,		/* CI needed here?? */
	},

[PMBM_I_ZTWOROM] = {
	  .pmbm_vaddr_ptr = &ztworom_vaddr,
	  .pmbm_paddr     = ZTWOROMBASE,
	  .pmbm_size      = (ZTWOROMTOP - ZTWOROMBASE),
	  .pmbm_flags     = PMBM_F_CI,
	},

	/* This entry zapped if not A1200 / A600. */
[PMBM_I_PCMCIA] = {
	  .pmbm_vaddr_ptr = &gayle_pcmcia_vaddr,
	  .pmbm_paddr     = GAYLE_PCMCIA_START,
	  .pmbm_size      = (GAYLE_PCMCIA_END - GAYLE_PCMCIA_START),
	  .pmbm_flags     = PMBM_F_CI,
	},

#ifdef DRACO
	/*
	 * Early list termination.  If the machine is a DraCo,
	 * we'll come back and set pmbm_vaddr to 0 so that it
	 * can skip past the entry and then process the DraCo
	 * specific bits.
	 */
[PMBM_I_DRACO_START] = {
	  .pmbm_vaddr = -1,
	},

[PMBM_I_DRACO_INTENA] = {
	  .pmbm_vaddr_ptr = (vaddr_t *)&draco_intena,
	  .pmbm_paddr     = DRACO_INTENA,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_INTPEN] = {
	  .pmbm_vaddr_ptr = (vaddr_t *)&draco_intpen,
	  .pmbm_paddr     = DRACO_INTPEN,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_INTFRC] = {
	  .pmbm_vaddr_ptr = (vaddr_t *)&draco_intfrc,
	  .pmbm_paddr     = DRACO_INTFRC,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_MISC] = {
	  .pmbm_vaddr_ptr = (vaddr_t *)&draco_misc,
	  .pmbm_paddr     = DRACO_INTFRC,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_IOCT] = {
	  .pmbm_vaddr_ptr = (vaddr_t *)&draco_ioct,
	  .pmbm_paddr     = DRACO_IOCT,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_SUPIO] = {
	  .pmbm_vaddr_ptr = &drsupio_vaddr,
	  .pmbm_paddr     = DRACO_SUPIO,
	  .pmbm_size      = PAGE_SIZE,
	  .pmbm_flags     = PMBM_F_CI,
	},

[PMBM_I_DRACO_SCSI] = {
	  .pmbm_vaddr_ptr = &drscsi_vaddr,
	  .pmbm_paddr     = DRACO_SCSI,
	  .pmbm_size      = PAGE_SIZE,
	},

#ifdef DEBUG_KERNEL_START
[PMBM_I_DRACO_BLT] = {
	  .pmbm_vaddr_ptr = &drblt_vaddr,
	  .pmbm_paddr     = DRACO_BLT,
	  .pmbm_size      = PAGE_SIZE,
	},
#endif /* DEBUG_KERNEL_START */
#endif /* DRACO */
#endif /* TABLE_DRIVEN_MAPPING */

	{ .pmbm_vaddr = -1 },
};

void *
chipmem_steal(long amount)
{
	/*
	 * steal from top of chipmem, so we don't collide with
	 * the kernel loaded into chipmem in the not-yet-mapped state.
	 */
	vaddr_t p = chipmem_end - amount;
	if (p & 1)
		p = p - 1;
	chipmem_end = p;
	if(chipmem_start > chipmem_end)
		panic("not enough chip memory");
	return((void *)p);
}

/*
 * XXX
 * used by certain drivers currently to allocate zorro II memory
 * for bounce buffers, if use_z2_mem is NULL, chipmem will be
 * returned instead.
 * XXX
 */
void *
alloc_z2mem(long amount)
{
	if (use_z2_mem && z2mem_end && (z2mem_end - amount) >= z2mem_start) {
		z2mem_end -= amount;
		return ((void *)z2mem_end);
	}
	return (alloc_chipmem(amount));
}


/*
 * this is the C-level entry function, it's called from locore.s.
 * Preconditions:
 *	Interrupts are disabled
 *	PA may not be == VA, so we may have to relocate addresses
 *		before enabling the MMU
 * 	Exec is no longer available (because we're loaded all over
 *		low memory, no ExecBase is available anymore)
 *
 * It's purpose is:
 *	Do the things that are done in locore.s in the hp300 version,
 *		this includes allocation of kernel maps and enabling the MMU.
 *
 * Some of the code in here is `stolen' from Amiga MACH, and was
 * written by Bryan Ford and Niklas Hallqvist.
 *
 * Very crude 68040 support by Michael L. Hitch.
 *
 */

int kernel_copyback = 1;

#if defined(DRACO) && defined(DEBUG_KERNEL_START)
vaddr_t drblt_vaddr;
#endif

__attribute__ ((no_instrument_function))
void
start_c(int id, u_int fphystart, u_int fphysize, u_int cphysize,
	char *esym_addr, u_int flags, u_long inh_sync, u_long boot_part,
	u_int reloff)
{
	extern char end[];
	struct cfdev *cd;
	paddr_t nextpa;
	vaddr_t nextva;
	paddr_t ptpa;
	psize_t ptsize;
	u_int ptextra, kstsize;
	paddr_t Sysptmap_pa;
	register st_entry_t sg_proto, *sg;
#if defined(M68040) || defined(M68060)
	register st_entry_t *esg;
#endif
	register pt_entry_t pg_proto, *pg, *epg;
	vaddr_t end_loaded;
	u_int ncd;
#if defined(M68040) || defined(M68060)
	u_int i, nl1desc, nl2desc;
#endif
	vaddr_t kva;
	struct boot_memlist *ml;

#ifdef DEBUG_KERNEL_START
	/* XXX this only is valid if Altais is in slot 0 */
	volatile u_int8_t *altaiscolpt = (u_int8_t *)(DRACO_BLT+0x3c8);
	volatile u_int8_t *altaiscol = (u_int8_t *)(DRACO_BLT+0x3c9);
#endif

#ifdef DEBUG_KERNEL_START
	if ((id>>24)==0x7D) {
		*altaiscolpt = 0;
		*altaiscol = 40;
		*altaiscol = 0;
		*altaiscol = 0;
	} else
((volatile struct Custom *)0xdff000)->color[0] = 0xa00;		/* RED */
#endif

#ifdef LIMITMEM
	if (fphysize > LIMITMEM*1024*1024)
		fphysize = LIMITMEM*1024*1024;
#endif

	RELOC(boot_fphystart, u_long) = fphystart;
	RELOC(boot_fphysize, u_long) = fphysize;
	RELOC(boot_cphysize, u_long) = cphysize;

	RELOC(machineid, int) = id;
	RELOC(chipmem_end, vaddr_t) = cphysize;
	RELOC(esym, char *) = esym_addr;
	RELOC(boot_flags, u_long) = flags;
	RELOC(boot_partition, u_long) = boot_part;
#ifdef GRF_AGA
	if (flags & 1)
		RELOC(aga_enable, u_long) |= 1;
#endif
	if (flags & (3 << 1))
		RELOC(noncontig_enable, u_long) = (flags >> 1) & 3;
#if NSER > 0
	if (flags & (1 << 3))
		RELOC(serconsole, int) = 0;
#endif

	RELOC(scsi_nosync, u_long) = inh_sync;

	/*
	 * the kernel ends at end(), plus the cfdev and memlist structures
	 * we placed there in the loader.  Correct for this now.  Also,
	 * account for kernel symbols if they are present.
	 */
	if (esym_addr == NULL)
		end_loaded = (vaddr_t)&end;
	else
		end_loaded = (vaddr_t)esym_addr;
	RELOC(ncfdev, int) = *(int *)(&RELOC(*(u_int *)end_loaded, u_int));
	RELOC(cfdev, struct cfdev *) = (struct cfdev *) ((int)end_loaded + 4);
	end_loaded += 4 + RELOC(ncfdev, int) * sizeof(struct cfdev);

	RELOC(memlist, struct boot_memlist *) =
	    (struct boot_memlist *)end_loaded;
	ml = &RELOC(*(struct boot_memlist *)end_loaded, struct boot_memlist);
	end_loaded = (vaddr_t)&((RELOC(memlist, struct boot_memlist *))->
	    m_seg[ml->m_nseg]);

	/*
	 * Get ZorroII (16-bit) memory if there is any and it's not where the
	 * kernel is loaded.
	 */
	struct boot_memseg *sp, *esp;
	if (ml->m_nseg > 0 && ml->m_nseg < VM_PHYSSEG_MAX &&
	    RELOC(use_z2_mem, int)) {
		sp = ml->m_seg;
		esp = sp + ml->m_nseg;
		for (; sp < esp; sp++) {
			if ((sp->ms_attrib & (MEMF_FAST | MEMF_24BITDMA))
			    != (MEMF_FAST|MEMF_24BITDMA))
				continue;
			if (sp->ms_start == fphystart)
				continue;
			RELOC(z2mem_end, paddr_t) =
			    sp->ms_start + sp->ms_size;
			RELOC(z2mem_start, paddr_t) =
			    RELOC(z2mem_end, paddr_t) - MAXPHYS *
			    RELOC(use_z2_mem, int) * 7;
			RELOC(ztwomem_npgs, u_int) =
			    (RELOC(z2mem_end, paddr_t) -
			    RELOC(z2mem_start, paddr_t)) / PAGE_SIZE;
			if ((RELOC(z2mem_end, paddr_t) -
			    RELOC(z2mem_start, paddr_t)) > sp->ms_size) {
				RELOC(ztwomem_npgs, u_int) = sp->ms_size /
				    PAGE_SIZE;
				RELOC(z2mem_start, paddr_t) =
				    RELOC(z2mem_end, paddr_t) - sp->ms_size;
			}
			break;
		}
	}

	/*
	 * Now populate the phys_seg_list[] for loading the pages into
	 * UVM later.
	 */
	phys_seg_list_t *ps = RELOC_ADDR(phys_seg_list[0], phys_seg_list_t);
	for (sp = ml->m_seg, esp = sp + ml->m_nseg, i = 0;
	     sp < esp && i < VM_PHYSSEG_MAX; sp++) {
		if ((sp->ms_attrib & MEMF_FAST) == 0) {
			/* skip if not FastMem */
			continue;
		}
		if (sp->ms_size == 0) {
			/* skip zero size segments */
			continue;
		}

		/* segment containing kernel is accounted for later. */

		ps->ps_start = ps->ps_avail_start = sp->ms_start;
		ps->ps_end = ps->ps_avail_end = sp->ms_start + sp->ms_size;

		RELOC(physmem, psize_t) += m68k_btop(sp->ms_size);

		/*
		 * Adjust ps_avail_end if this was the segment that
		 * Zorro II DMA bounce buffers were stolen from.
		 * Per above, z2mem_end will be equal to ps_end
		 * if this is that segment, and the bounce buffers
		 * are stolen from the end of the segment, so we
		 * adjust ps_avail_end to z2mem_start.
		 */
		if (ps->ps_end == RELOC(z2mem_end, paddr_t)) {
			ps->ps_avail_end = RELOC(z2mem_start, paddr_t);
		}
		ps++;
		i++;
	}

	/*
	 * Scan ConfigDev list and get size of Zorro I/O boards that are
	 * outside the Zorro II I/O area.
	 */
	for (RELOC(zbus_avail, u_int) = 0, cd =
	    &RELOC(*RELOC(cfdev, struct cfdev *),struct cfdev),
	    ncd = RELOC(ncfdev, int); ncd > 0; ncd--, cd++) {
		int bd_type = cd->rom.type & (ERT_TYPEMASK | ERTF_MEMLIST);

		/*
		 * Hack to support p5bus and p5pb on CyberStorm Mk-III / PPC
		 * and Blizzard PPC. XXX: this hack should only be active if
		 * non-autoconfiguring CyberVision PPC or BlizzardVision PPC
		 * was found. 
		 */
		if (cd->rom.manid == 8512 && 
		    (cd->rom.prodid == 100 || cd->rom.prodid == 110)) 
			RELOC(zbus_avail, u_int) += m68k_round_page(0x1400000);
#if NZ3RAMBD > 0
		if (z3rambd_match_id(cd->rom.manid, cd->rom.prodid) > 0)
		{
			/* XXX: remove board from memlist */
		} else
#endif
		if (bd_type != ERT_ZORROIII &&
		    (bd_type != ERT_ZORROII || isztwopa(cd->addr)))
			continue;	/* It's not Z2 or Z3 I/O board */
		/*
		 *  Hack to adjust board size for Zorro III boards that
		 *  do not specify an extended size or subsize.  This is
		 *  specifically for the GVP Spectrum and hopefully won't
		 *  break with other boards that configure like this.
		 */
		if (bd_type == ERT_ZORROIII &&
		    !(cd->rom.flags & ERFF_EXTENDED) &&
		    (cd->rom.flags & ERT_Z3_SSMASK) == 0)
			cd->size = 0x10000 <<
			    ((cd->rom.type - 1) & ERT_MEMMASK);

		RELOC(zbus_avail, u_int) += m68k_round_page(cd->size);
	}

#ifdef TABLE_DRIVEN_MAPPING
	/*
	 * Now that we know sizes of the Z2MEM bounce buffer area and
	 * the Zbus I/O area, fill in the entries in machine_bootmap[].
	 */
	struct pmap_bootmap *pmbm_base;

	pmbm_base = RELOC_ADDR(machine_bootmap[0], struct pmap_bootmap);
	if (RELOC(z2mem_end, paddr_t)) {
		pmbm_base[PMBM_I_ZTWOMEM].pmbm_paddr =
		    RELOC(z2mem_start, paddr_t);
		pmbm_base[PMBM_I_ZTWOMEM].pmbm_size =
		    RELOC(z2mem_end, paddr_t) -
		    RELOC(z2mem_start, paddr_t);
	}
	if (RELOC(zbus_avail, u_int)) {
		pmbm_base[PMBM_I_ZBUS].pmbm_size = RELOC(zbus_avail, u_int);
	}
#ifdef DRACO
	if ((id >> 24) == 0x7D) {
		/*
		 * Zap the entries that don't apply to DraCo.
		 */
		for (i = PMBM_I_DRACO_STARTZAP; i < PMBM_I_DRACO_START; i++) {
			pmbm_base[i].pmbm_size = 0;
		}

		/*
		 * Fixup the CIA entry.
		 */
		pmbm_base[PMBM_I_CIA].pmbm_paddr = DRACO_CIA;
		pmbm_base[PMBM_I_CIA].pmbm_size = 0x2000;

		/*
		 * Now clear the early-list termination so that the
		 * DraCo entries will be found.  The size of this
		 * entry is 0, so it will be skipped.
		 */
		pmbm_base[PMBM_I_DRACO_START].pmbm_vaddr = 0;
	}
#endif /* DRACO */
	/*
	 * Zap the PCMCIA region if we're not on an A1200 or A600.
	 */
	if ((id >> 16) != 1200 && (id >> 16) != 600) {
		pmbm_base[PMBM_I_PCMCIA].pmbm_size = 0;
	}

	/*
	 * Now count up the number of PTEs that are needed for all of
	 * these static mappings so it can be factored into the initial
	 * kernel PT size.
	 */
	for (i = 0, ptextra = 0; pmbm_base[i].pmbm_vaddr != -1; i++) {
		if (pmbm_base[i].pmbm_size == 0) {
			continue;
		}
		ptextra += m68k_btop(pmbm_base[i].pmbm_size);
	}
#else /* ! TABLE_DRIVEN_MAPPING */
#ifdef DRACO
	if ((id>>24)==0x7D) {
		ptextra = NDRCCPG
		    + RELOC(ztwomem_npgs, u_int)
		    + btoc(RELOC(zbus_avail, u_int));
	} else
#endif
	{
		ptextra = NCHIPMEMPG + NCIAPG + NZTWOROMPG +
		    RELOC(ztwomem_npgs, u_int) +
		    btoc(RELOC(zbus_avail, u_int));
		if ((id >> 16) == 1200 || (id >> 16) == 600) {
			ptextra += NPCMCIAPG;
		}
	}
#endif /* TABLE_DRIVEN_MAPPING */

	/*
	 * assume KVA_MIN == 0.  We subtract the kernel code (and
	 * the configdev's and memlists) from the virtual and
	 * physical starts and ends.
	 */
	nextva = end_loaded;
	nextva = m68k_round_page(nextva);
	nextpa = (paddr_t)nextva + fphystart;

	/*
	 * save KVA of lwp0 u-area and allocate it.
	 */
	RELOC(lwp0uarea, vaddr_t) = nextva;
	nextpa += USPACE;
	nextva += USPACE;

#if defined(M68040) || defined(M68060)
	if (RELOC(mmutype, int) == MMU_68040)
		kstsize = MAXKL2SIZE / (NPTEPG/SG4_LEV2SIZE);
	else
#endif
		kstsize = 1;

	/*
	 * allocate the kernel segment table
	 */
	RELOC(Sysseg_pa, u_int) = nextpa;
	nextpa += PAGE_SIZE * kstsize;
	RELOC(Sysseg, u_int) = nextva;
	nextva += PAGE_SIZE * kstsize;

	/*
	 * allocate kernel page table map
	 */
	RELOC(Sysptmap, u_int) = nextva;
	nextva += PAGE_SIZE;
	Sysptmap_pa = nextpa;
	nextpa += PAGE_SIZE;

	/*
	 * allocate initial page table pages
	 */
	ptpa = nextpa;
	ptsize =
	    (RELOC(Sysptsize, u_int) + howmany(ptextra, NPTEPG)) << PGSHIFT;

	nextva += ptsize;
	nextpa += ptsize;

	/*
	 * Sysmap is now placed at the end of Supervisor virtual address space.
	 */
	RELOC(Sysmap, u_int *) = (u_int *)SYSMAP_VA;

	/*
	 * initialize segment table and page table map
	 */
#if defined(M68040) || defined(M68060)
	if (RELOC(mmutype, int) == MMU_68040) {
		/*
		 * First invalidate the entire "segment table" pages
		 * (levels 1 and 2 have the same "invalid" values).
		 */
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		esg = &sg[kstsize * NPTEPG];
		while (sg < esg)
			*sg++ = SG_NV;
		/*
		 * Initialize level 2 descriptors (which immediately
		 * follow the level 1 table).  We need:
		 *	NPTEPG / SG4_LEV3SIZE
		 * level 2 descriptors to map each of the nptpages
		 * pages of PTEs.  Note that we set the "used" bit
		 * now to save the HW the expense of doing it.
		 */
		nl2desc = (ptsize >> PGSHIFT) * (NPTEPG / SG4_LEV3SIZE);
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		sg = &sg[SG4_LEV1SIZE];
		esg = &sg[nl2desc];
		sg_proto = ptpa | SG_U | SG_RW | SG_V;
		while (sg < esg) {
			*sg++ = sg_proto;
			sg_proto += (SG4_LEV3SIZE * sizeof (st_entry_t));
		}

		/*
		 * Initialize level 1 descriptors.  We need:
		 *	howmany(nl2desc, SG4_LEV2SIZE)
		 * level 1 descriptors to map the 'nl2desc' level 2's.
		 */
		nl1desc = howmany(nl2desc, SG4_LEV2SIZE);
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		esg = &sg[nl1desc];
		sg_proto = (paddr_t)&sg[SG4_LEV1SIZE] | SG_U | SG_RW | SG_V;
		while (sg < esg) {
			*sg++ = sg_proto;
			sg_proto += (SG4_LEV2SIZE * sizeof(st_entry_t));
		}

		/* Sysmap is last entry in level 1 */
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		sg = &sg[SG4_LEV1SIZE - 1];
		*sg = sg_proto;

		/*
		 * Kernel segment table at end of next level 2 table
		 */
		i = SG4_LEV1SIZE + (nl1desc * SG4_LEV2SIZE);
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		sg = &sg[i + SG4_LEV2SIZE - (NPTEPG / SG4_LEV3SIZE)];
		esg = &sg[NPTEPG / SG4_LEV3SIZE];
		sg_proto = Sysptmap_pa | SG_U | SG_RW | SG_V;
		while (sg < esg) {
			*sg++ = sg_proto;
			sg_proto += (SG4_LEV3SIZE * sizeof (st_entry_t));
		}

		/* Include additional level 2 table for Sysmap in protostfree */
		RELOC(protostfree, u_int) =
		    (~0U << (1 + nl1desc + 1)) /* & ~(~0U << MAXKL2SIZE) */;

		/*
		 * Initialize Sysptmap
		 */
		pg = (pt_entry_t *)Sysptmap_pa;
		epg = &pg[ptsize >> PGSHIFT];
		pg_proto = ptpa | PG_RW | PG_CI | PG_V;
		while (pg < epg) {
			*pg++ = pg_proto;
			pg_proto += PAGE_SIZE;
		}
		/*
		 * Invalidate rest of Sysptmap page
		 */
		epg = (pt_entry_t *)(Sysptmap_pa + PAGE_SIZE - sizeof(st_entry_t));
		while (pg < epg)
			*pg++ = SG_NV;
		pg = (pt_entry_t *)Sysptmap_pa;
		pg = &pg[SYSMAP_VA >> SEGSHIFT];
		*pg = Sysptmap_pa | PG_RW | PG_CI | PG_V;
	} else
#endif /* M68040 */
	{
		/*
		 * Map the page table pages in both the HW segment table
		 * and the software Sysptmap.
		 */
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		pg = (pt_entry_t *)Sysptmap_pa;
		epg = &pg[ptsize >> PGSHIFT];
		sg_proto = ptpa | SG_RW | SG_V;
		pg_proto = ptpa | PG_RW | PG_CI | PG_V;
		while (pg < epg) {
			*sg++ = sg_proto;
			*pg++ = pg_proto;
			sg_proto += PAGE_SIZE;
			pg_proto += PAGE_SIZE;
		}
		/*
		 * invalidate the remainder of each table
		 */
		epg = (pt_entry_t *)Sysptmap_pa;
		epg = &epg[TIA_SIZE];
		while (pg < epg) {
			*sg++ = SG_NV;
			*pg++ = PG_NV;
		}
		sg = (st_entry_t *)RELOC(Sysseg_pa, u_int);
		sg = &sg[SYSMAP_VA >> SEGSHIFT];
		pg = (pt_entry_t *)Sysptmap_pa;
		pg = &pg[SYSMAP_VA >> SEGSHIFT];
		*sg = Sysptmap_pa | SG_RW | SG_V;
		*pg = Sysptmap_pa | PG_RW | PG_CI | PG_V;
		/* XXX zero out rest of page? */
	}

	/*
	 * initialize kernel page table page(s) (assume load at VA 0)
	 */
	pg_proto = fphystart | PG_RO | PG_V;	/* text pages are RO */
	pg       = (pt_entry_t *)ptpa;
	*pg++ = PG_NV;				/* Make page 0 invalid */
	pg_proto += PAGE_SIZE;
	for (kva = PAGE_SIZE; kva < (vaddr_t)etext;
	     kva += PAGE_SIZE, pg_proto += PAGE_SIZE)
		*pg++ = pg_proto;

	/*
	 * data, bss and dynamic tables are read/write
	 */
	pg_proto = (pg_proto & PG_FRAME) | PG_RW | PG_V;

#if defined(M68040) || defined(M68060)
	/*
	 * Map the kernel segment table cache invalidated for 68040/68060.
	 * (for the 68040 not strictly necessary, but recommended by Motorola;
	 *  for the 68060 mandatory)
	 */
	if (RELOC(mmutype, int) == MMU_68040) {

		if (RELOC(kernel_copyback, int))
			pg_proto |= PG_CCB;

		/*
		 * ASSUME: segment table and statically allocated page tables
		 * of the kernel are contiguously allocated, start at
		 * Sysseg and end at the current value of nextva.
		 */
		for (; kva < RELOC(Sysseg, u_int);
		     kva += PAGE_SIZE, pg_proto += PAGE_SIZE)
			*pg++ = pg_proto;

		pg_proto = (pg_proto & ~PG_CCB) | PG_CI;
		for (; kva < nextva; kva += PAGE_SIZE, pg_proto += PAGE_SIZE)
			*pg++ = pg_proto;

		pg_proto = (pg_proto & ~PG_CI);
		if (RELOC(kernel_copyback, int))
			pg_proto |= PG_CCB;
	}
#endif
	/*
	 * go till end of data allocated so far
	 * plus lwp0 u-area (to be allocated)
	 */
	for (; kva < nextva; kva += PAGE_SIZE, pg_proto += PAGE_SIZE)
		*pg++ = pg_proto;
	/*
	 * invalidate remainder of kernel PT
	 */
	while (pg < (pt_entry_t *) (ptpa + ptsize))
		*pg++ = PG_NV;

	/*
	 * validate internal IO PTEs following current nextva
	 */
	pg = &((u_int *)ptpa)[nextva >> PGSHIFT];
#ifdef TABLE_DRIVEN_MAPPING
	for (struct pmap_bootmap *pmbm = pmbm_base; pmbm->pmbm_vaddr != -1;
	     pmbm++) {
		if (pmbm->pmbm_size == 0) {
			continue;
		}
		*(vaddr_t *)PMAP_BOOTSTRAP_RELOC_GLOB(pmbm->pmbm_vaddr_ptr) =
		    nextva + (pmbm->pmbm_paddr & PAGE_MASK);
		if (pmbm->pmbm_flags & PMBM_F_VAONLY) {
			nextva += pmbm->pmbm_size;
			pg     += m68k_btop(pmbm->pmbm_size);
			continue;
		}
		pg_proto = m68k_trunc_page(pmbm->pmbm_paddr) | PG_RW | PG_V;
		if (pmbm->pmbm_flags & PMBM_F_CI) {
			pg_proto |= PG_CI;
		}
		for (psize_t size = pmbm->pmbm_size; size != 0;
		     size -= PAGE_SIZE) {
			*pg++     = pg_proto;
			pg_proto += PAGE_SIZE;
			nextva   += PAGE_SIZE;
		}
	}
#else /* ! TABLE_DRIVEN_MAPPING */
#ifdef DRACO
	if ((id >> 24) == 0x7D) {
		pg_proto = PG_RW | PG_CI | PG_V;

		RELOC(draco_intena, vaddr_t) =
		    nextva | (DRACO_INTENA & PAGE_MASK);
		*pg++ = m68k_trunc_page(DRACO_INTENA) | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(draco_intpen, vaddr_t) =
		    nextva | (DRACO_INTPEN & PAGE_MASK);
		*pg++ = m68k_trunc_page(DRACO_INTPEN) | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(draco_intfrc, vaddr_t) =
		    nextva | (DRACO_INTFRC & PAGE_MASK);
		*pg++ = m68k_trunc_page(DRACO_INTFRC) | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(draco_misc, vaddr_t) =
		    nextva | (DRACO_MISC & PAGE_MASK);
		*pg++ = m68k_trunc_page(DRACO_MISC) | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(draco_ioct, vaddr_t) = nextva;
		*pg++ = DRACO_IOCT | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(drsupio_vaddr, vaddr_t) = nextva;
		*pg++ = DRACO_SUPIO | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(cia_vaddr, vaddr_t) = nextva;
		*pg++ = DRACO_CIA | pg_proto;
		nextva += PAGE_SIZE;

		RELOC(drscsi_vaddr, vaddr_t) = nextva;
		*pg++ = DRACO_SCSI | pg_proto;
		nextva += PAGE_SIZE;

#ifdef DEBUG_KERNEL_START
		/*
		 * early rollcolor Altais mapping
		 * XXX (only works if in slot 0)
		 */
		RELOC(drblt_vaddr, vaddr_t) = nextva;
		*pg++ = DRACO_BLT | pg_proto;
		nextva += PAGE_SIZE;
#endif /* DEBUG_KERNEL_START */
	} else
#endif /* DRACO */
	{
		RELOC(chipmem_vaddr, vaddr_t) = nextva;
		pg_proto = CHIPMEMBASE | PG_RW | PG_CI | PG_V;
						/* CI needed here?? */
		while (pg_proto < CHIPMEMTOP) {
			*pg++     = pg_proto;
			pg_proto += PAGE_SIZE;
			nextva   += PAGE_SIZE;
		}
	}
	if (RELOC(z2mem_end, paddr_t)) {			/* XXX */
		RELOC(ztwomem_vaddr, vaddr_t) = nextva;
		pg_proto = RELOC(z2mem_start, paddr_t) |	/* XXX */
		    PG_RW | PG_V;				/* XXX */
		while (pg_proto < RELOC(z2mem_end, paddr_t)) { /* XXX */
			*pg++ = pg_proto;			/* XXX */
			pg_proto += PAGE_SIZE;			/* XXX */
			nextva   += PAGE_SIZE;
		}						/* XXX */
	}							/* XXX */
#ifdef DRACO
	if ((id >> 24) != 0x7D)
#endif
	{
		RELOC(cia_vaddr, vaddr_t) = nextva | (CIABASE & PAGE_MASK);
		pg_proto = m68k_trunc_page(CIABASE) | PG_RW | PG_CI | PG_V;
		while (pg_proto < CIATOP) {
			*pg++     = pg_proto;
			pg_proto += PAGE_SIZE;
			nextva   += PAGE_SIZE;
		}

		RELOC(ztworom_vaddr, vaddr_t) = nextva;
		pg_proto  = ZTWOROMBASE | PG_RW | PG_CI | PG_V;
		while (pg_proto < ZTWOROMTOP) {
			*pg++     = pg_proto;
			pg_proto += PAGE_SIZE;
			nextva   += PAGE_SIZE;
		}
	}
	if ((id >> 16) == 1200 || (id >> 16) == 600) {
		RELOC(gayle_pcmcia_vaddr, vaddr_t) = nextva;
		pg_proto = GAYLE_PCMCIA_START | PG_RW | PG_CI | PG_V;
		while (pg_proto < GAYLE_PCMCIA_END) {
			*pg++     = pg_proto;
			pg_proto += PAGE_SIZE;
			nextva   += PAGE_SIZE;
		}
	}

	/*
	 *[ following page tables MAY be allocated to ZORRO3 space,
	 * but they're then later mapped in autoconf.c ]
	 */
	zbus_vaddr = nextva;
	nextva += RELOC(zbus_avail, u_int);
#endif /* TABLE_DRIVEN_MAPPING */

#define	SYSMAP(c, v, n)	\
	RELOC(v, c) = (c)nextva; nextva += ((n)*PAGE_SIZE);

	SYSMAP(void *	,CADDR1	 ,1					)
	SYSMAP(void *	,CADDR2	 ,1					)
	SYSMAP(vaddr_t	,cpu_info_primary.ci_tmpva_vmmap,1		)
	SYSMAP(void *	,msgbufaddr ,btoc(m68k_round_page(MSGBUFSIZE))	)

	RELOC(virtual_avail, u_int) = nextva;
	RELOC(virtual_end, u_int) = VM_MAX_KERNEL_ADDRESS;

#if defined(M68020) || defined(M68030)
	/*
	 * set this before copying the kernel, so the variable is updated in
	 * the `real' place too. protorp[0] is already preset to the
	 * CRP setting.
	 */
	RELOC(protorp[1], u_int) = RELOC(Sysseg_pa, u_int);
#endif

	RELOC(start_c_nextpa, u_int) = nextpa;

	/*
	 * Custom chipset is mapped in our Zorro II area.
	 */
#ifdef DRACO
	if ((id >> 24) != 0x7D)
#endif
		RELOC(custom_vaddr, vaddr_t) =
		    RELOC(ztworom_vaddr, vaddr_t) - ZTWOROMBASE + CUSTOMBASE;

	/*
	 * copy over the kernel (and all now initialized variables)
	 * to fastram.  DONT use bcopy(), this beast is much larger
	 * than 128k !
	 */
	if (reloff == 0) {
		register paddr_t *lp, *le, *fp;

		lp = (paddr_t *)0;
		le = (paddr_t *)end_loaded;
		fp = (paddr_t *)fphystart;
		while (lp < le)
			*fp++ = *lp++;
	}
	RELOC(kernel_reloc_offset, paddr_t) = fphystart;

#ifdef DEBUG_KERNEL_START
	if ((id>>24)==0x7D) {
		*altaiscolpt = 0;
		*altaiscol = 40;
		*altaiscol = 40;
		*altaiscol = 0;
	} else
((volatile struct Custom *)0xdff000)->color[0] = 0xAA0;		/* YELLOW */
#endif
	/*
	 * prepare to enable the MMU
	 */
#if defined(M68040) || defined(M68060)
	if (RELOC(mmutype, int) == MMU_68040) {
		if (id & AMIGA_68060) {
			/* do i need to clear the branch cache? */
			__asm volatile (	".word 0x4e7a,0x0002;"
					"orl #0x400000,%%d0;"
					".word 0x4e7b,0x0002" : : : "d0");
		}

		/*
		 * movel Sysseg_pa,%a0;
		 * movec %a0,%srp;
		 */

		__asm volatile ("movel %0,%%a0; .word 0x4e7b,0x8807"
		    : : "a" (RELOC(Sysseg_pa, u_int)) : "a0");

#ifdef DEBUG_KERNEL_START
		if ((id>>24)==0x7D) {
			*altaiscolpt = 0;
			*altaiscol = 40;
			*altaiscol = 33;
			*altaiscol = 0;
		} else
((volatile struct Custom *)0xdff000)->color[0] = 0xA70;		/* ORANGE */
#endif
		return;
	}
#endif /* M68040 || M68060 */
#if defined(M68020) || defined(M68030)
	/*
	 * setup and load SRP (see pmap.h)
	 */
	__asm volatile ("pmove %0@,%%srp":: "a" (&RELOC(protorp, u_int)));
#endif /* M68020 || M68030 */
}

void *
start_c_finish(void)
{
#ifdef	P5PPC68KBOARD
        struct cfdev *cdp, *ecdp;
#endif

#ifdef DEBUG_KERNEL_START
#ifdef DRACO
	if ((id >> 24) == 0x7D) { /* mapping on, is_draco() is valid */
		int i;
		/* XXX experimental Altais register mapping only */
		altaiscolpt = (volatile u_int8_t *)(drblt_vaddr + 0x3c8);
		altaiscol = altaiscolpt + 1;
		for (i=0; i<140000; i++) {
			*altaiscolpt = 0;
			*altaiscol = 0;
			*altaiscol = 40;
			*altaiscol = 0;
		}
	} else
#endif
((volatile struct Custom *)custom_vaddr)->color[0] = 0x0a0;	/* GREEN */
#endif

	/*
	 * Vector initialization for special motherboards
	 */
#ifdef DRACO
	extern char DraCoIntr[], DraCoLev1intr[], DraCoLev2intr[];
	u_char dracorev;

	dracorev = is_draco();
	if (dracorev) {
		if (dracorev >= 4) {
			vectab[24+1] = DraCoLev1intr;
			vectab[24+2] = DraCoIntr;
		} else {
			vectab[24+1] = DraCoIntr;
			vectab[24+2] = DraCoLev2intr;
		}
		vectab[24+3] = DraCoIntr;
		vectab[24+4] = DraCoIntr;
		vectab[24+5] = DraCoIntr;
		vectab[24+6] = DraCoIntr;
	}
#endif

	void *ksp = pmap_bootstrap2();

	machine_init_common(start_c_nextpa);

	/*
	 * to make life easier in locore.s, set these addresses explicitly
	 */
	CIAAbase = cia_vaddr + CIA_A_BIAS;
	CIABbase = cia_vaddr;
	CUSTOMbase = custom_vaddr;
#ifdef DRACO
	if (! is_draco())
#endif
	{
		INTREQRaddr = (vaddr_t)&custom.intreqr;
		INTREQWaddr = (vaddr_t)&custom.intreq;
	}
	/*
	 * Get our chip memory allocation system working
	 */
	chipmem_start += chipmem_vaddr;
	chipmem_end   += chipmem_vaddr;

	if (z2mem_end) {
		z2mem_start = ztwomem_vaddr;
		z2mem_end = ztwomem_vaddr + ztwomem_npgs * PAGE_SIZE;
	}

	/*
	 * disable all interrupts but enable allow them to be enabled
	 * by specific driver code (global int enable bit)
	 */
#ifdef DRACO
	if (is_draco()) {
		/* XXX to be done. For now, just: */
		*draco_intena = 0;
		*draco_intpen = 0;
		*draco_intfrc = 0;
		ciaa.icr = 0x7f;			/* and keyboard */
		ciab.icr = 0x7f;			/* and again */

		draco_ioct->io_control &=
		    ~(DRCNTRL_KBDINTENA|DRCNTRL_FDCINTENA); /* and another */

		draco_ioct->io_status2 &=
		    ~(DRSTAT2_PARIRQENA|DRSTAT2_TMRINTENA); /* some more */

		*(volatile u_int8_t *)(drsupio_vaddr + 1 +
		    4*(0x3F8 + 1)) = 0;			    /* and com0 */

		*(volatile u_int8_t *)(drsupio_vaddr + 1 +
		    4*(0x2F8 + 1)) = 0;			    /* and com1 */

		draco_ioct->io_control |= DRCNTRL_WDOGDIS; /* stop Fido */
		*draco_misc &= ~1/*DRMISC_FASTZ2*/;

	} else
#endif
	{
		custom.intena = 0x7fff;			/* disable ints */
		custom.intena = INTF_SETCLR | INTF_INTEN;
							/* but allow them */
		custom.intreq = 0x7fff;			/* clear any current */
		ciaa.icr = 0x7f;			/* and keyboard */
		ciab.icr = 0x7f;			/* and again */

		/*
		 * remember address of read and write intena register for use
		 * by extended spl?() macros.
		 */
		amiga_intena_read  = &custom.intenar;
		amiga_intena_write = &custom.intena;
	}

	/*
	 * This is needed for 3000's with superkick ROM's. Bit 7 of
	 * 0xde0002 enables the ROM if set. If this isn't set the machine
	 * has to be powercycled in order for it to boot again. ICKA! RFH
	 */
	if (is_a3000()) {
		volatile unsigned char *a3000_magic_reset;

		a3000_magic_reset = (volatile unsigned char *)ztwomap(0xde0002);

		/* Turn SuperKick ROM (V36) back on */
		*a3000_magic_reset |= 0x80;
	}

#ifdef	P5PPC68KBOARD
	/*
	 * Are we an P5 PPC/68K board? install different reset
	 * routine.
	 */

        for (cdp = cfdev, ecdp = &cfdev[ncfdev]; cdp < ecdp; cdp++) {
		if (cdp->rom.manid == 8512 &&
		    (cdp->rom.prodid == 100 || cdp->rom.prodid == 110)) {
		    		p5ppc = 1;
				break;
			}
        }
#endif
	/*
	 * preliminary delay divisor value
	 */

	if (machineid & AMIGA_68060)
		delay_divisor = delay_divisor_est60(80); /* 80 MHz 68060 BTC */

	else if (machineid & AMIGA_68040)
		delay_divisor = delay_divisor_est40(40); /* 40 MHz 68040 */

	else if (machineid & AMIGA_68030)
		delay_divisor = delay_divisor_est(50); /* 50 MHz 68030 */

	else
		delay_divisor = delay_divisor_est(33); /* 33 MHz 68020 */

	return ksp;
}

void
rollcolor(int color)
{
	int s, i;

	s = splhigh();
	/*
	 * need to adjust count -
	 * too slow when cache off, too fast when cache on
	 */
	for (i = 0; i < 400000; i++)
		((volatile struct Custom *)CUSTOMbase)->color[0] = color;
	splx(s);
}

int
mm_md_readwrite(dev_t dev, struct uio *uio)
{

	switch (minor(dev)) {
	default:
		return ENXIO;
	}
}
