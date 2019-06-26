#if defined(CONFIG_TARGET_FIREANT_REAL)
#define _DDR_DUMMY 0
#define _DDR_EMU 0
#define data_training 1
#define init_by_pub 1
#else
#define _DDR_DUMMY 0
#define _DDR_EMU 1
#endif
