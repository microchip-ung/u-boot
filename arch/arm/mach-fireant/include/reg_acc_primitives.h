#ifndef _REG_ACC_PRIMITIVES
#define _REG_ACC_PRIMITIVES

static inline u32 reg_read(void * addr)
{
	return readl(addr);
}

static inline void reg_write(u32 val, void * addr)
{
	writel(val, addr);
	dmb();
}

// Macros used to make code easier to maintain and read
// Code looks similar to erf
// The macros below build expressions with the macros defined in the header files
// Support for replicated registers needs to be added

// read register
#define rd_reg(tgt,grp,reg) \
	reg_read(VTSS_##tgt##_##grp##_##reg)

// write register
#define wr_reg(tgt,grp,reg,val) \
	reg_write(val,VTSS_##tgt##_##grp##_##reg)

// write field, source shadow, destination shadow
#define wr_fld_s_s(shadow_val,tgt,grp,reg,fld,fld_val) \
    ((shadow_val & (~VTSS_M_##tgt##_##grp##_##reg##_##fld)) | VTSS_F_##tgt##_##grp##_##reg##_##fld(fld_val) )

// write field, source reg, destination shadow
#define wr_fld_r_s(tgt,grp,reg,fld,fld_val) \
    wr_fld_s_s(rd_reg(tgt,grp,reg),tgt,grp,reg,fld,fld_val)

// write field, source shadow, destination reg
#define wr_fld_s_r(shadow_val,tgt,grp,reg,fld,fld_val) \
    wr_reg(tgt,grp,reg,wr_fld_s_s(shadow_val,tgt,grp,reg,fld,fld_val))

// write field, source reg, destination reg
#define wr_fld_r_r(tgt,grp,reg,fld,fld_val) \
    wr_fld_s_r(rd_reg(tgt,grp,reg),tgt,grp,reg,fld,fld_val)   

// read field, source shadow
#define rd_fld_s(shadow_val,tgt,grp,reg,fld) \
    VTSS_X_##tgt##_##grp##_##reg##_##fld(shadow_val)

// read field, source register
#define rd_fld_r(tgt,grp,reg,fld) \
    rd_fld_s(rd_reg(tgt,grp,reg),tgt,grp,reg,fld)

#endif
