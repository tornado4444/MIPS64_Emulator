#pragma once

#include <stdint.h>

// DECODING INSTRUCTIONS
/* TODO
	This is temporary, since it is just for testing,
	there are few instructions and in fact it will take a long time and be difficult to do at first,
	then I will change it. In general, this will need to be transferred to decode.c when it is available
	- Multiple formats;
	- Operation code tables;
	- Disassembler;
	- Decoder tests separate from the CPU;
	- Different ISA versions;
	- MIPS64 Release 2 and Release 6 + other Releases;
	- microMIPS;(not even)
	Separate representation of the decoded instruction.
	In addition, we must not forget that coprocessors are not implemented, so there is simply no point in adding the possibility now.
*/
typedef struct Mips64Decoded {
	uint32_t raw;

	uint8_t opcode;
	uint8_t rs;
	uint8_t rt;
	uint8_t rd;
	uint8_t shift_amount;
	uint8_t function;
	uint8_t base;

	uint16_t immediate;
	uint16_t offset;
	uint32_t shamt;
	uint32_t target;
} Mips64Decoded;

typedef enum Mips64Opcode {
	MIPS64_OPCODE_SPECIAL   = 0x00,
	// REGIMM ON FUTURE = 0x01
	MIPS64_OPCODE_J			= 0x02,
	MIPS64_OPCODE_JAL		= 0x03,
	MIPS64_OPCODE_BEQ		= 0x04,
	MIPS64_OPCODE_BNE		= 0x05,
	MIPS64_OPCODE_BLEZ		= 0x06,
	MIPS64_OPCODE_BGTZ		= 0x07,
	MIPS64_OPCODE_ADDI      = 0x08, // +
	MIPS64_OPCODE_ADDIU     = 0x09, // +
	MIPS64_OPCODE_SLTI		= 0x0A,
	MIPS64_OPCODE_SLTIU		= 0x0B,
	MIPS64_OPCODE_ANDI		= 0x0C,
	MIPS64_OPCODE_ORI		= 0x0D,
	MIPS64_OPCODE_XORI		= 0x0E,
	MIPS64_OPCODE_LUI		= 0x0F,
	MIPS64_OPCODE_COP0		= 0x10,
	MIPS64_OPCODE_COP1		= 0x11,
	MIPS64_OPCODE_COP2		= 0x12,
	MIPS64_OPCODE_COP1X		= 0x13,
	MIPS64_OPCODE_BEQL		= 0x14, // WARNING: Removed for Release 6
	MIPS64_OPCODE_BNEL		= 0x15,
	MIPS64_OPCODE_BLEZL		= 0x16, // WARNING: Removed for Release 6
	MIPS64_OPCODE_BGTZL		= 0x17,	// WARNING: Removed for Release 6
	MIPS64_OPCODE_DADDI		= 0x18,
	MIPS64_OPCODE_DADDIU	= 0x19,
	MIPS64_OPCODE_LDL		= 0x1A,
	MIPS64_OPCODE_LDR		= 0x1B,
	// SPECIAL2 = 0x1C,
	MIPS64_OPCODE_JALX		= 0x1D,
	// SPECIAL3 = 0x1F,
	MIPS64_OPCODE_LB		= 0x20,
	MIPS64_OPCODE_LH		= 0x21,
	MIPS64_OPCODE_LWL		= 0x22,
	MIPS64_OPCODE_LW		= 0x23,
	MIPS64_OPCODE_LBU		= 0x24,
	MIPS64_OPCODE_LHU		= 0x25,
	MIPS64_OPCODE_LWR		= 0x26,
	MIPS64_OPCODE_LWU		= 0x27,
	MIPS64_OPCODE_SB		= 0x28, // +
	MIPS64_OPCODE_SH		= 0x29,
	MIPS64_OPCODE_SWL		= 0x2A,
	MIPS64_OPCODE_SW		= 0x2B,
	MIPS64_OPCODE_SDL		= 0x2C,
	MIPS64_OPCODE_SDR		= 0x2D,
	MIPS64_OPCODE_SWR		= 0x2E,
	MIPS64_OPCODE_CACHE		= 0x2F,
	MIPS64_OPCODE_LL		= 0x30,
	MIPS64_OPCODE_LWC1		= 0x31,
	MIPS64_OPCODE_LWC2		= 0x32,
	MIPS64_OPCODE_PREF		= 0x33,
	MIPS64_OPCODE_LLD		= 0x34,
	MIPS64_OPCODE_LDC1		= 0x35,
	MIPS64_OPCODE_LDC2		= 0x36,
	MIPS64_OPCODE_LD		= 0x37,
	MIPS64_OPCODE_SC		= 0x38,
	MIPS64_OPCODE_SWC1		= 0x39,
	MIPS64_OPCODE_SWC2		= 0x3A,
	MIPS64_OPCODE_SCD		= 0x3C,
	MIPS64_OPCODE_SDC1		= 0x3D,
	MIPS64_OPCODE_SDC2		= 0x3E,
	MIPS64_OPCODE_SD		= 0x3F,
} Mips64Opcode;

typedef enum Mips64Function {
	MIPS64_FUNCT_SLL		= 0x00,
	// MIPS64_FUNCT_SRL		= 0x00,
	MIPS64_FUNCT_MOVCI		= 0x01,
	MIPS64_FUNCT_SRL		= 0x02,
	MIPS64_FUNCT_SRA		= 0x03,
	MIPS64_FUNCT_SLLV		= 0x04,
	MIPS64_FUNCT_SRLV		= 0x06,
	MIPS64_FUNCT_SRAV		= 0x07,
	MIPS64_FUNCT_JR			= 0x08,
	MIPS64_FUNCT_JALR		= 0x09,
	MIPS64_FUNCT_MOVZ		= 0x0A,
	MIPS64_FUNCT_MOVN		= 0x0B,
	MIPS64_FUNCT_SYSCALL	= 0x0C,
	MIPS64_FUNCT_BREAK		= 0x0D,
	MIPS64_FUNCT_SYNC		= 0x0F,
	MIPS64_FUNCT_MFHI		= 0x10,
	MIPS64_FUNCT_MTHI		= 0x11,
	MIPS64_FUNCT_MFLO		= 0x12,
	MIPS64_FUNCT_MTLO		= 0x13,
	MIPS64_FUNCT_DSLLV		= 0x14,
	MIPS64_FUNCT_DSRLV		= 0x16,	
	MIPS64_FUNCT_DSRAV		= 0x17,
	MIPS64_FUNCT_MULT		= 0x18,
	MIPS64_FUNCT_MULTU		= 0x19,
	MIPS64_FUNCT_DIV		= 0x1A,
	MIPS64_FUNCT_DIVU		= 0x1B,
	MIPS64_FUNCT_DMULT		= 0X1C,
	MIPS64_FUNCT_DMULTU		= 0X1D,
	MIPS64_FUNCT_DDIV		= 0x1E,
	MIPS64_FUNCT_DDIVU		= 0x1F,
	MIPS64_FUNCT_ADD		= 0x20, // +
	MIPS64_FUNCT_ADDU		= 0x21, // +
	MIPS64_FUNCT_SUB		= 0x22, // +
	MIPS64_FUNCT_SUBU		= 0x23, // +
	MIPS64_FUNCT_AND		= 0x24, // +
	MIPS64_FUNCT_OR			= 0x25, // +
	MIPS64_FUNCT_XOR		= 0x26, // +
	MIPS64_FUNCT_NOR		= 0x27, // +
	MIPS64_FUNCT_SLT		= 0x2A,
	MIPS64_FUNCT_SLTU		= 0x2B,
	MIPS64_FUNCT_DADD	    = 0x2C,
	MIPS64_FUNCT_DADDU		= 0x2D,
	MIPS64_FUNCT_DSUB		= 0x30,
	MIPS64_FUNCT_TGE		= 0x30,
	MIPS64_FUNCT_TGEU		= 0x31,
	MIPS64_FUNCT_DSUBU		= 0x31,
	MIPS64_FUNCT_TLT		= 0x32,
	MIPS64_FUNCT_TLTU		= 0x33,
	MIPS64_FUNCT_TEQ		= 0x34,
	MIPS64_FUNCT_TNE		= 0x36,
	MIPS64_FUNCT_DSLL		= 0x38,
	MIPS64_FUNCT_DSRL		= 0x3A,
	MIPS64_FUNCT_DSRA		= 0x3B,
	MIPS64_FUNCT_DSLL32		= 0x3C,
	MIPS64_FUNCT_DSRL32		= 0x3E,
	MIPS64_FUNCT_DSRA32		= 0x3F
} Mips64Function;

typedef enum Mips64Sync {
	/*
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|	Older instructions	|	Younger							|							|					|
	|			|			|	which must reach	|	instructions					|	Older instructions		|					|
	|			|			|	the load/store		|	which must reach				|	which must be			|					|
	|			|			|	ordering point		|	the load/store					|	globally performed when	|					|
	|	Code	|	Name	|	before the SYNC		|	ordering point					|	the SYNC				|					|
	|			|			|	instruction			|	only after the SYNC instruction	|	instruction				|					|
	|			|			|	completes.			|	completes.						|	completes				|	Compliance		|
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|	Loads, Stores		|			Loads, Stores 			|							|					|
	|			|			|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|					|
	|			|	SYNC	|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|					|
	|			|	or		|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|					|
	|	0x0		|	SYNC 0	|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|					|
	|			|			|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|					|
	|			|			|	Loads, Stores		|			Loads, Stores 			|	Loads, Stores			|	Required		|
	-------------------------------------------------------------------------------------------------------------------------------------
	*/
	SYNC_FULL, // SYNC || SYNC0 - Required 
	/*
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|	Older instructions	|	Younger							|							|					|
	|			|			|	which must reach	|	instructions					|	Older instructions		|					|
	|			|			|	the load/store		|	which must reach				|	which must be			|					|
	|			|			|	ordering point		|	the load/store					|	globally performed when	|					|
	|	Code	|	Name	|	before the SYNC		|	ordering point					|	the SYNC				|					|
	|			|			|	instruction			|	only after the SYNC instruction	|	instruction				|					|
	|			|			|	completes.			|	completes.						|	completes				|	Compliance		|
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|		Stores			|			Stores 					|							|					|
	|			|			|		Stores			|			Stores 					|							|					|
	|			|	SYNC_WMB|		Stores			|			Stores 					|							|					|
	|			|	or		|		Stores			|			Stores 					|							|					|
	|	0x4		|	SYNC 4	|		Stores			|			Stores 					|							|					|
	|			|			|		Stores			|			Stores 					|							|					|
	|			|			|		Stores			|			Stores 					|							|	Optional		|
	-------------------------------------------------------------------------------------------------------------------------------------
	*/
	SYNC_WMB,  // SYNC_WMB || SYNC4 - Optional
	/*
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|	Older instructions	|	Younger							|							|					|
	|			|			|	which must reach	|	instructions					|	Older instructions		|					|
	|			|			|	the load/store		|	which must reach				|	which must be			|					|
	|			|			|	ordering point		|	the load/store					|	globally performed when	|					|
	|	Code	|	Name	|	before the SYNC		|	ordering point					|	the SYNC				|					|
	|			|			|	instruction			|	only after the SYNC instruction	|	instruction				|					|
	|			|			|	completes.			|	completes.						|	completes				|	Compliance		|
	-------------------------------------------------------------------------------------------------------------------------------------
	|			|			|		Loads, Stores	|			Loads, Stores			|							|					|
	|			|			|		Loads, Stores	|			Loads, Stores			|							|					|
	|			|	SYNC_MB |		Loads, Stores	|			Loads, Stores			|							|					|
	|			|	or		|		Loads, Stores	|			Loads, Stores			|							|					|
	|	0x10	|	SYNC 16	|		Loads, Stores	|			Loads, Stores			|							|					|
	|			|			|		Loads, Stores	|			Loads, Stores			|							|					|
	|			|			|		Loads, Stores	|			Loads, Stores			|							|	Optional		|
	-------------------------------------------------------------------------------------------------------------------------------------
	*/
	SYNC_MB, 
	SYNC_ACQUIRE, 
	SYNC_RELEASE,  
	SYNC_RMB, 
	// TODO LATER BEEN Implementation-Specific and Vendor Specific Sync Types
	/* TODO
		0x14 - 0x1F; RESERVED
		Reserved for MIPS Technologies for future extension of the architecture.
	*/
} Mips64Sync;

// RELEASE DECODE INSTRUCTION
void mips64_decode_instruction(uint32_t raw, Mips64Decoded* out_instruction);


