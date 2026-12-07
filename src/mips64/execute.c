#include <stdio.h>
#include <immintrin.h>
#include <intrin.h>
#include <inttypes.h> // for GCC / CLANG

#include "mips64/execute.h"

//////// TODO SPECIAL2, SPECIAL3 LATER!!!!

// TODO WARNING!!!!! THIS FILE WILL BE REWRITE ON C++ IN FUTURE

static uint64_t sign_extension(uint16_t value)
{
	return (uint64_t)(int64_t)(int16_t)value;
}

static uint64_t sign_extend32(uint32_t value) {
	return (uint64_t)(int64_t)(int32_t)value;
}

static uint64_t zero_extend(uint16_t zero_extend_value) {
	return (uint64_t)zero_extend_value;
}

static bool NotWordValue(uint64_t value) {
	return value != (uint64_t)(int64_t)(uint32_t)(int32_t)value;
}

static uint64_t arithmetic_shift_left64(uint64_t value, uint32_t shift) {
	if (shift == 0u) {
		return value;
	}

	uint64_t result = value << shift;

	if ((value & UINT64_C(0x8000000000000000)) != 0u) {
		uint64_t sign_mask = UINT64_MAX << (64u - shift);

		result |= sign_mask;
	}

	return result;
}

static uint64_t arithmetic_shift_right64(uint64_t value, uint32_t shift) {
	if (shift == 0u) {
		return value;
	}

	uint64_t result = value >> shift;

	if ((value & UINT64_C(0x8000000000000000)) != 0u) {
		uint64_t sign_mask = UINT64_MAX << (64u - shift);
		
		result |= sign_mask;
	}

	return result;
}

// TODO THIS LATER
//static unsigned mips64_architecture_revision(
//	const Mips64Emulator* emulator)
//{
//	return (unsigned)emulator->config.isa_release;
//}

static uint32_t rotate_right32(uint32_t value, uint32_t shift) {
	shift &= 0x1FU;

	if (shift == 0u) {
		return value;
	}

	return (value >> shift) | (value << (32u - shift));
}

static Mips64Status SyncOperation(uint8_t stype) {
	switch (stype) {
	case SYNC_FULL:
		break;
	case SYNC_WMB:
		break;
	case SYNC_ACQUIRE:
		break;
	case SYNC_RMB:
		break;
	default:
		printf("Cannot to find SYNC instruction");
		return MIPS64_STATUS_INTERNAL_ERROR;
	}

	return MIPS64_STATUS_OK;
}
/* TODO
	Even if the logic is not correct (at the moment, it requires a guest MIPS CPU, not Windows/Linux), but for the implementation of COP0 in the future, I will most likely have to use it. For now, I will leave it, despite the fact that I will rewrite it in C++
*/

//static Mips64Status SignalException(uint8_t stype) {
//#if defined _WIN32
//	__try {
//
//	}
//	__finally {
//
//	}
//#elif defined (__GNUC__) || defined(__clang__)
//	__try {
//		long addr = 0x0L;
//		*(int*)addr = 0;
//	}
//	__catch{
//		printf("ERROR\n");
//	}
//#endif
//	return MIPS64_STATUS_OK;
//}

static Mips64Status mips64_execute_nop(Mips64CPU* cpu, const Mips64Decoded* instruction) { //  0x000000
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}


	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
} 

static Mips64Status mips64_execute_ssnop(Mips64CPU* cpu, const Mips64Decoded* instruction) { //  0x000000
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	 * Functional interpreter:
	 * superscalar issue behavior is not modeled yet.
	 */

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}


// =================================================================OPCODE==============================
static Mips64Status mips64_execute_addi(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (!cpu->gpr[instruction->rs]) {
		UNPREDICTABLE;
	}

	uint64_t value = (uint64_t)(uint32_t)(uint32_t)cpu->gpr[instruction->rs];
	uint64_t immediate = sign_extension(instruction->immediate);

	uint64_t temp = value + immediate;
	if (temp > INT32_MAX || temp < INT32_MIN) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = (uint64_t)(int64_t)(int32_t)temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_addiu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (!cpu->gpr[instruction->rs]) {
		UNPREDICTABLE;
	}
	
	uint64_t value = (uint64_t)(uint32_t)(uint32_t)cpu->gpr[instruction->rs];

	uint64_t temp = value + sign_extension(instruction->immediate);

	if (instruction->rt != 0) {
		cpu->gpr[instruction->rt] = (uint64_t)(int64_t)(int32_t)temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_andi(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs] & zero_extend(instruction->immediate);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_beq(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = (cpu->gpr[instruction->rs] == cpu->gpr[instruction->rt]);

	// if GPR[rs] = GPR[rt] then branch
	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_beql(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = (cpu->gpr[instruction->rs] == cpu->gpr[instruction->rt]);
	
	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
		cpu->branch_mode = MIPS64_BRANCH_LIKELY;

		cpu->pc += 4;
	}
	else {
		cpu->pc += 8;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_bgtz(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		Operation:
		I: target_offset ← sign_extend(offset || 0^2)
			condition ← GPR[rs] > 0^GPRLEN
		0^GPRLEN - for MIPS64 it's 64 zero bits, since in our case it will read the full 64-bits
		I+1: if condition then
			PC ← PC + target_offset
		endif
	*/

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = cpu->gpr[instruction->rs] > INT64_C(0);  

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_bgtzl(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = (cpu->gpr[instruction->rs] > INT64_C(0));

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
		cpu->branch_mode = MIPS64_BRANCH_LIKELY;

		cpu->pc += 4;
	}
	else {
		cpu->pc += 8;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_blez(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = cpu->gpr[instruction->rs] <= INT64_C(0);

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_blezl(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = cpu->gpr[instruction->rs] <= INT64_C(0);

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
		cpu->branch_mode = MIPS64_BRANCH_LIKELY;

		cpu->pc += 4;
	}
	else {
		cpu->pc += 8;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_bltz(Mips64CPU* cpu, const Mips64Decoded* instruction) {

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = cpu->gpr[instruction->rs] < INT64_C(0);

	if (condition) {
		cpu->branch_target = cpu->pc + INT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

// TODO REGIMM!!!!!
//static Mips64Status mips64_execute_bltzall(Mips64CPU* cpu, const Mips64Decoded* instruction) {
//
//	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
//	bool condition = cpu->gpr[instruction->rs] < INT64_C(0);
//
//
//	if (condition) {
//		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;
//
//		cpu->branch_pending = true;
//	}
//
//	cpu->gpr[31] = UINT64_C(8);
//
//	return MIPS64_STATUS_OK;
//}

static Mips64Status mips64_execute_bne(Mips64CPU* cpu, const Mips64Decoded* instruction)  {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = (cpu->gpr[instruction->rs] != cpu->gpr[instruction->rt]);

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_bnel(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}


	int64_t target_offset = (int64_t)(int16_t)instruction->offset * INT64_C(4);
	bool condition = (cpu->gpr[instruction->rs] != cpu->gpr[instruction->rt]);

	if (condition) {
		cpu->branch_target = cpu->pc + UINT64_C(4) + (uint64_t)target_offset;

		cpu->branch_pending = true;
		cpu->branch_mode = MIPS64_BRANCH_LIKELY;

		cpu += 4;
	}
	else {
		cpu += 8;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

// TODO CACHE
// static Mips64Status mips64_execute_daddi(Mips64CPU* cpu, const Mips64Decoded* instruction) {}
static Mips64Status mips64_execute_daddi(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t lhs = (int64_t)cpu->gpr[instruction->rs];
	int64_t imm = (int64_t)(int16_t)instruction->immediate;

	/*
		TODO CHECK ON FUTURE THE TEST FOR CORRECT! OPERATION FROM DOCUMENTATION:
			temp ← (GPR[rs]63||GPR[rs]) + sign_extend(immediate)
			if (temp64 ≠ temp63) then
				SignalException(IntegerOverflow)
			else
				GPR[rt] ← temp63..0
			endif
	*/
	if ((imm > 0 && lhs > INT64_MAX - imm) || (imm < 0 && lhs < INT64_MIN - imm)) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	int64_t temp = lhs + imm;

	if (instruction->rt != 0) {
		cpu->gpr[instruction->rt] = (uint64_t)temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_daddiu(Mips64CPU* cpu, const Mips64Decoded* instruction) { 
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t source = cpu->gpr[instruction->rs];

	uint64_t imm = sign_extension(instruction->immediate);

	uint64_t temp = source + imm;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_j(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t instr_index = (uint64_t)cpu->target & UINT32_C(0X3FFFFFF);

	uint64_t target_pc = cpu->pc + UINT64_C(4);

	uint64_t pc_upper = target_pc & UINT64_C(0xFFFFFFFFF0000000);
	 
	uint64_t target_low = instr_index << 2;

	uint64_t target = pc_upper | target_low;

	cpu->branch_target = target;
	cpu->branch_pending = true;

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc = target_pc;

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jal(Mips64CPU* cpu, const Mips64Decoded* instruction) { 
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t instr_index = (uint64_t)instruction->target & UINT32_C(0X3FFFFFF);

	uint64_t target_pc = cpu->pc + UINT64_C(4);

	uint64_t pc_upper = target_pc & UINT64_C(0xFFFFFFFFF0000000);

	uint64_t target_low = instr_index << 2;

	uint64_t target = pc_upper | target_low;

	cpu->gpr[31] = cpu->pc + UINT64_C(8);

	cpu->branch_target = target;
	cpu->branch_pending = true;

	cpu->gpr[0] = target_pc;
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jalx(Mips64CPU* cpu, const Mips64Decoded* instruction) { 
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		JALX requires microMIPS or MIPS16e support.
		Not implemented yet.
	 */

	/*uint64_t instr_index = (uint64_t)instruction->target & UINT32_C(0X3FFFFFF);

	uint64_t target_pc = cpu->pc + UINT64_C(4);

	uint64_t pc_upper = target_pc & UINT64_C(0xFFFFFFFFF0000000);

	uint64_t target_low = instr_index << 2;

	uint64_t target = pc_upper | target_low;

	cpu->gpr[31] = cpu->pc + UINT64_C(8);

	cpu->branch_target = target;
	cpu->branch_pending = true;

	cpu->gpr[0] = target_pc;
	cpu->pc += UINT64_C(4);*/

	/*TODO
		ISAMode when been COP0!!!!!
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lb(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/
	
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
			memdoubleword ← LoadMemory (CCA, BYTE, pAddr, vAddr, DATA)
			byte ← vAddr2..0 xor BigEndianCPU3
			GPR[rt] ← sign_extend(memdoubleword7+8*byte..8*byte)
	*/
	
	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(int16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);
	
	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	int64_t value = (uint64_t)(int64_t)(int8_t)byte;
	
	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lbu(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
			memdoubleword ← LoadMemory (CCA, BYTE, pAddr, vAddr, DATA)
			byte ← vAddr2..0 xor BigEndianCPU3
			GPR[rt] ← sign_extend(memdoubleword7+8*byte..8*byte)
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lbu(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
			memdoubleword ← LoadMemory (CCA, BYTE, pAddr, vAddr, DATA)
			byte ← vAddr2..0 xor BigEndianCPU3
			GPR[rt] ← sign_extend(memdoubleword7+8*byte..8*byte)
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ld(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/*
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			if vAddr2..0 ≠ 03 then
			SignalException(AddressError)
			endif
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			memdoubleword ← LoadMemory (CCA, DOUBLEWORD, pAddr, vAddr, DATA)
			GPR[rt] ← memdoubleword
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ldc1(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory /*, later const FPU* fpu*/) {
	if (cpu == NULL || instruction == NULL || memory == NULL /* || fpu == NULL*/) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	/* TODO
	* https://wiki.chuang.ac.cn/_media/md00087-2b-mips64bis-afp-05.04.pdf
	* Page 208, Volume II-A, Load Doubleword to Floating Point
	* Format: LDC1 ft, offset(base);
	* Description: FPR[ft] ← memory[GPR[base] + offset]
	* FPR - it's parametr on FPU(Floating Point Unit), will been release later
	* The contents of the 64-bit doubleword at the memory location specified by the aligned effective address are fetched
	* and placed in FPR ft. The 16-bit signed offset is added to the contents of GPR base to form the effective address.
	* Restrictions:
	* An Address Error exception occurs if EffectiveAddress2..0 ≠ 0 (not doubleword-aligned).
	* Operation:
	* vAddr ← sign_extend(offset) + GPR[base]
	* if vAddr2..0 ≠ 03 then
	* SignalException(AddressError)
	* endif
	* (pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
	* memdoubleword ← LoadMemory(CCA, DOUBLEWORD, pAddr, vAddr, DATA)
	* StoreFPR(ft, UNINTERPRETED_DOUBLEWORD, memdoubleword)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ldc2(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory /*, later const COP2* cop2*/) {
	if (cpu == NULL || instruction == NULL || memory == NULL /* || cop2 == cop*/) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	/* TODO
	* https://wiki.chuang.ac.cn/_media/md00087-2b-mips64bis-afp-05.04.pdf
	* Page 209, Volume II-A, Load Doubleword to Coprocessor 2
	* Format: LDC2 rt, offset(base) MIPS32(and MPS64)
	* Purpose: Load Doubleword to Coprocessor 2
	* To load a doubleword from memory to a Coprocessor 2 register
	* Description: CPR[2,rt,0] ← memory[GPR[base] + offset]
	* The contents of the 64-bit doubleword at the memory location specified by the aligned effective address are fetched
	* and placed in Coprocessor 2 register rt. The 16-bit signed offset is added to the contents of GPR base to form the
	* effective address.
	* Restrictions:
	* An Address Error exception occurs if EffectiveAddress2..0 ≠ 0 (not doubleword-aligned).
	* Operation:
	* vAddr ← sign_extend(offset) + GPR[base]
	* if vAddr2..0 ≠ 03 then SignalException(AddressError) endif
	* (pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
	* memdoubleword ← LoadMemory(CCA, DOUBLEWORD, pAddr, vAddr, DATA)
	* CPR[2,rt,0] ← memdoubleword
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ldl(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory /*, later const COP2* cop2*/) {
	if (cpu == NULL || instruction == NULL || memory == NULL /* || cop2 == cop*/) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	/* TODO
	* https://wiki.chuang.ac.cn/_media/md00087-2b-mips64bis-afp-05.04.pdf
	* Page 210-211, Volume II-A, Load Doubleword Left
	* Format: LDL rt, offset(base) 
	* Purpose: Load Doubleword Left 
	* Description: GPR[rt] <- GPR[rt] MERGE(merge in MIPS64 mean not merge sort, it's mean what need )
	* Operation:
	* 	vAddr ← sign_extend(offset) + GPR[base]
	* 	(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
	* 	pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
	* 	if BigEndianMem = 0 then
	* 	pAddr ← pAddrPSIZE-1..3 || 03
	* 	endif
	* 	byte ← vAddr2..0 xor BigEndianCPU3
	* 	memdoubleword ← LoadMemory (CCA, byte, pAddr, vAddr, DATA)
	* 	GPR[rt] ← memdoublworde7+8*byte..0 || GPR[rt]55–8*byte..0
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ldr(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory /*, later const COP2* cop2*/) {
	if (cpu == NULL || instruction == NULL || memory == NULL /* || cop2 == cop*/) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	/* TODO
	* https://wiki.chuang.ac.cn/_media/md00087-2b-mips64bis-afp-05.04.pdf
	* Page 210-211, Volume II-A, Load Doubleword Right
	* Operation: 64-bit processors
	*	vAddr ← sign_extend(offset) + GPR[base]
	*	(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
	*	pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
	*	if BigEndianMem = 1 then
	*	pAddr ← pAddrPSIZE-1..3 || 03
	*	endif
	*	byte ← vAddr2..0 xor BigEndianCPU3
	*	memdoubleword ← LoadMemory (CCA, byte, pAddr, vAddr, DATA)
	*	GPR[rt] ← GPR[rt]63..64-8*byte || memdoubleword63..8*byte
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lh(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			if vAddr2..0 ≠ 03 then
			SignalException(AddressError)
			endif
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			memdoubleword ← LoadMemory (CCA, DOUBLEWORD, pAddr, vAddr, DATA)
			GPR[rt] ← memdoubleword
	*/

	int64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(int16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	int64_t value = (uint64_t)(int64_t)(int8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lhu(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
			vAddr ← sign_extend(offset) + GPR[base]
			if vAddr2..0 ≠ 03 then
			SignalException(AddressError)
			endif
			(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
			memdoubleword ← LoadMemory (CCA, DOUBLEWORD, pAddr, vAddr, DATA)
			GPR[rt] ← memdoubleword
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ll(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 02 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		memdoubleword ← LoadMemory (CCA, WORD, pAddr, vAddr, DATA)
		byte ← vAddr2..0 xor (BigEndianCPU || 02)
		GPR[rt] ← sign_extend(memdoubleword31+8*byte..8*byte)
		LLbit ← 1
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lld(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr2..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		memdoubleword ← LoadMemory (CCA, DOUBLEWORD, pAddr, vAddr, DATA)
		GPR[rt] ← memdoubleword
		LLbit ← 1
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lui(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = sign_extension(instruction->immediate);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lw(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 02 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		memdoubleword ← LoadMemory (CCA, WORD, pAddr, vAddr, DATA)
		byte ← vAddr2..0 xor (BigEndianCPU || 02)
		GPR[rt] ← sign_extend(memdoubleword31+8*byte..8*byte)
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	int64_t value = (uint64_t)(int64_t)(int8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lwl(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		if BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..3 || 03
		endif
		byte ← 0 || (vAddr1..0 xor BigEndianCPU2)
		word ← vAddr2 xor BigEndianCPU
		memdoubleword ← LoadMemory (CCA, byte, pAddr, vAddr, DATA)
		temp ← memdoubleword31+32*word-8*byte..32*word || GPR[rt]23-8*byte..0
		GPR[rt] ← (temp31)32 || temp
	*/

	uint64_t address = cpu->gpr[instruction->base + (uint64_t)(int64_t)(uint16_t)instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lwr(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	/* TODO
	* GPR[rt] <- GPR[rt] MERGE memory[GPR[base] + offset] - where MERGE is not the merge sort
	* MERGE - is to fill left part of 64 - bits registers. Later need make that
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		if BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..3 || 03
		endif
		byte ← vAddr1..0 xor BigEndianCPU2
		word ← vAddr2 xor BigEndianCPU
		memdoubleword ← LoadMemory (CCA, byte, pAddr, vAddr, DATA)
		temp ← GPR[rt]31..32-8*byte || memdoubleword31+32*word..32*word+8*byte
		if byte = 4 then
		utemp ← (temp31)32 /* loaded bit 31, must sign extend 
		else // one of the following two behaviors: 
			utemp ← GPR[rt]63..32	// leave what was there alone 
			utemp ←(GPR[rt]31)32	// sign-extend bit 31 
		endif
		GPR[rt] ← utemp || temp
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_lwu(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	/* TODO
		NEED BEEN RELEASE LATER!!!!! WHILE IGNORE THIS!
	*/

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: LWU rt, offset(base) 
		Description: GPR[rt] ← memory[GPR[base] + offset]
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 02 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, LOAD)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		memdoubleword ← LoadMemory (CCA, WORD, pAddr, vAddr, DATA)
		byte ← vAddr2..0 xor (BigEndianCPU || 02)
		GPR[rt] ← 032 || memdoubleword31+8*byte..8*byte
	*/

	uint64_t address = cpu->gpr[instruction->base + instruction->offset];

	uint8_t byte;
	Mips64MemoryStatus memory_status = mips64_memory_read8(memory, address, &byte);

	if (memory_status != MIPS64_MEMORY_OK) {
		return MIPS64_MEMORY_ERROR;
	}

	/* TODO
		vAddr -> is a virtual memory, we are not using it at the moment, been using later;
		pAddr -> is a PhysicalAddress been release later too
	*/
	uint64_t value = (uint64_t)(int64_t)(uint8_t)byte;

	if (instruction->rt != 0u) {
		cpu->gpr[instruction->rt] = value;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_pref(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	* Description: prefetch_memory(GPR[base] + offset)
	* Operation:
		vAddr ← GPR[base] + sign_extend(offset)
		(pAddr, CCA) ← AddressTranslation(vAddr, DATA, LOAD)
		Prefetch(CCA, pAddr, vAddr, DATA, hint)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sb(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		bytesel ← vAddr2..0 xor BigEndianCPU3
		datadoubleword ← GPR[rt]63–8*bytesel..0 || 08*bytesel
		StoreMemory (CCA, BYTE, datadoubleword, pAddr, vAddr, DATA)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sb(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	* IN FUTURE FOR THIS ALL MAYBE NEED BEEN RELEASE IN C++ FOR THE EXECUTE.C BECAUSE THERE ARE THE ATOMIC MAN :)
		Format: SC rt, offset(base)
		Description: if atomic_update then memory[GPR[base] + offset] ← GPR[rt], GPR[rt] ← 1
		else GPR[rt] ← 0

		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 02 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		bytesel ← vAddr2..0 xor (BigEndianCPU || 02)
		datadoubleword ← GPR[rt]63-8*bytesel..0 || 08*bytesel
		if LLbit then
		StoreMemory (CCA, WORD, datadoubleword, pAddr, vAddr, DATA)
		endif
		GPR[rt] ← 063 || LLbit
		LLbit ← 0 // if Config5LLB=1, SC always clears LLbit regardless of address match
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_scd(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	/* TODO
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr2..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		datadoubleword ← GPR[rt]
		StoreMemory (CCA, DOUBLEWORD, datadoubleword, pAddr, vAddr, DATA)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}


static Mips64Status mips64_execute_sd(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {

	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	* IN FUTURE FOR THIS ALL MAYBE NEED BEEN RELEASE IN C++ FOR THE EXECUTE.C BECAUSE THERE ARE THE ATOMIC MAN :)
		Format: SCD rt, offset(base)
		Description: if atomic_update then memory[GPR[base] + offset] ← GPR[rt], GPR[rt] ← 1
		else GPR[rt] ← 0

		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr2..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		datadoubleword ← GPR[rt]
		if LLbit then
		StoreMemory (CCA, DOUBLEWORD, datadoubleword, pAddr, vAddr, DATA)
		endif
		GPR[rt] ← 063 || LLbit
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sdc1(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: SDC2 rt, offset(base) 
		Description: memory[GPR[base] + offset] ← CPR[2,rt,0]
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr2..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation(vAddr, DATA, STORE)
		datadoubleword ← CPR[2,rt,0]
		StoreMemory(CCA, DOUBLEWORD, datadoubleword, pAddr, vAddr, DATA
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sdc2(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: SDC1 ft, offset(base)
		Description: memory[GPR[base] + offset] ← FPR[ft](for FPU)
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr2..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation(vAddr, DATA, STORE)
		datadoubleword ← ValueFPR(ft, UNINTERPRETED_DOUBLEWORD)
		StoreMemory(CCA, DOUBLEWORD, datadoubleword, pAddr, vAddr, DATA)
	*/

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sdl(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: SDL rt, offset(base)
		Description: memory[GPR[base] + offset] ← Some_Bytes_From GPR[rt];
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		If BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..3 || 03
		endif
		bytesel ← vAddr2..0 xor BigEndianCPU3
		datadoubleword ← 056–8*bytesel || GPR[rt]63..56–8*bytesel
		StoreMemory (CCA, byte, datadoubleword, pAddr, vAddr, DATA)
	*/

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sdr(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: SDR rt, offset(base)
		Description: memory[GPR[base] + offset] ← Some_Bytes_From GPR[rt];
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		If BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..3 || 03
		endif
		bytesel ← vAddr1..0 xor BigEndianCPU3
		datadoubleword ← GPR[rt]63–8*bytesel || 08*bytesel
		StoreMemory (CCA, DOUBLEWORD-byte, datadoubleword, pAddr, vAddr, DATA)
	*/

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sh(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		Format: SH rt, offset(base)
		Description: memory[GPR[base] + offset] ← Some_Bytes_From GPR[rt];
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr0 ≠ 0 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian2 || 0))
		bytesel ← vAddr2..0 xor (BigEndianCPU2 || 0)
		datadoubleword ← GPR[rt]63–8*bytesel..0 || 08*bytesel
		StoreMemory (CCA, HALFWORD, datadoubleword, pAddr, vAddr, DATA)
	*/

	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_slt(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t v1 = (int64_t)cpu->gpr[instruction->rs];
	int64_t v2 = (int64_t)cpu->gpr[instruction->rt];


	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = (v1 < v2) ? INT64_C(1) : INT64_C(0);
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_slti(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t v1 = (int64_t)cpu->gpr[instruction->rs];
	int64_t v2 = sign_extension(instruction->immediate);


	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = (v1 < v2) ? UINT64_C(1) : UINT64_C(0);
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sltiu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = instruction->immediate;


	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = (v1 < v2) ? UINT64_C(1) : UINT64_C(0);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sw(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = (int32_t)cpu->gpr[instruction->rs];
	uint64_t value = (int64_t)cpu->gpr[instruction->rt];

	uint64_t temp = value - s;

	if (UINT64_MAX < temp || temp > UINT64_MAX) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_swс1(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	* Format: SWC2 rt, offset(base)
		Purpose: Store Word from Floating Point
		To store a word from an FPR to memory
		Description: memory[GPR[base] + offset] ← FPR[ft
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 03 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation(vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		bytesel ← vAddr2..0 xor (BigEndianCPU || 02)
		datadoubleword ← ValueFPR(ft, UNINTERPRETED_WORD) || 08*bytesel
		StoreMemory(CCA, WORD, datadoubleword, pAddr, vAddr, DATA)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_swс2(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	* Format: SWC2 rt, offset(base)
		Purpose: Store Word from Coprocessor 2
		Description: memory[GPR[base] + offset] ← CPR[2,rt,0]
		Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		if vAddr1..0 ≠ 02 then
		SignalException(AddressError)
		endif
		(pAddr, CCA) ← AddressTranslation(vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor (ReverseEndian || 02))
		bytesel ← vAddr2..0 xor (BigEndianCPU || 02)
		datadoubleword ← CPR[2,rt,0]63-8*bytesel..0 || 08*bytesel
		StoreMemory(CCA, WORD, datadoubleword, pAddr, vAddr, DATA)
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_swl(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		If BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..2 || 02
		endif
		byte ← vAddr1..0 xor BigEndianCPU2
		if (vAddr2 xor BigEndianCPU) = 0 then
		datadoubleword ← 032 || 024-8*byte || GPR[rt]31..24-8*byte
		else
		datadoubleword ← 024-8*byte || GPR[rt]31..24-8*byte || 032
		endif
		StoreMemory(CCA, byte, datadoubleword, pAddr, vAddr, DATA)
	*/
	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_swr(Mips64CPU* cpu, const Mips64Decoded* instruction, const Memory* memory) {
	if (cpu == NULL || instruction == NULL || memory == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
	Operation:
		vAddr ← sign_extend(offset) + GPR[base]
		(pAddr, CCA) ← AddressTranslation (vAddr, DATA, STORE)
		pAddr ← pAddrPSIZE-1..3 || (pAddr2..0 xor ReverseEndian3)
		If BigEndianMem = 0 then
		pAddr ← pAddrPSIZE-1..2 || 02
		endif
		byte ← vAddr1..0 xor BigEndianCPU2
		if (vAddr2 xor BigEndianCPU) = 0 then
		datadoubleword ← 032 || 024-8*byte || GPR[rt]31..24-8*byte
		else
		datadoubleword ← 024-8*byte || GPR[rt]31..24-8*byte || 032
		endif
		StoreMemory(CCA, byte, datadoubleword, pAddr, vAddr, DATA)
	*/
	uint8_t byte;

	uint64_t memory_address = cpu->gpr[instruction->base + instruction->offset];

	if (memory_address != 0u) {
		memory_address = cpu->gpr[instruction->rt];
	}

	mips64_memory_read8(memory, memory_address, &byte);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_xor(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	uint64_t result = v1 | v2;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_xori(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = zero_extend(instruction->immediate);

	uint64_t result = v1 | v2;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

// =================================================================FUNCT==============================
static Mips64Status mips64_execute_add(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (!cpu->gpr[instruction->rs] || cpu->gpr[instruction->rt]) {
		UNPREDICTABLE;
	}

	int64_t l = (int64_t)(int32_t)(uint32_t)cpu->gpr[instruction->rs];
	int64_t r = (int64_t)(int32_t)(uint32_t)cpu->gpr[instruction->rt];

	int64_t temp = l + r;

	if (temp > INT32_MAX || temp < INT32_MIN) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = (uint64_t)(int64_t)(int32_t)temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_addu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}


	int64_t l = (int64_t)(int32_t)(uint32_t)cpu->gpr[instruction->rs];
	int64_t r = (int64_t)(int32_t)(uint32_t)cpu->gpr[instruction->rt];

	int64_t temp = l + r;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = (uint64_t)(int64_t)(int32_t)temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_and(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs] & cpu->gpr[instruction->rd];
	
	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dadd(Mips64CPU* cpu, const Mips64Decoded* instruction) { // Operation: GPR[rt]  GPR[rs] + sign_extend(immediate)
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t rhs = (int64_t)cpu->gpr[instruction->rs];
	int64_t rts = (int64_t)cpu->gpr[instruction->rt];

	if ((rts > 0 && rhs > INT64_MAX - rts) || (rts < 0 && rhs < INT64_MIN - rts)) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs] + cpu->gpr[instruction->rt];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_daddu(Mips64CPU* cpu, const Mips64Decoded* instruction) { // Operation: GPR[rt]  GPR[rs] + sign_extend(immediate)
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	
	uint64_t temp = cpu->gpr[instruction->rs] + cpu->gpr[instruction->rt];

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}


static Mips64Status mips64_execute_ddiv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	(int64_t)cpu->lo = cpu->gpr[instruction->rs] / cpu->gpr[instruction->rt];
	(int64_t)cpu->hi = cpu->gpr[instruction->rs] % cpu->gpr[instruction->rt];

	if (cpu->gpr[instruction->rt] != 0) {
		UNPREDICTABLE;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ddivu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	uint64_t inst_rs = cpu->gpr[instruction->rs];
	uint64_t inst_rt = cpu->gpr[instruction->rt];


	if (cpu->gpr[instruction->rt] == UINT64_C(0)) {
		UNPREDICTABLE;
	}

	uint64_t q = inst_rs / inst_rt;
	uint64_t r = inst_rs % inst_rt;

	cpu->lo = q;
	cpu->hi = r;

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_div(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int32_t q = (int32_t)cpu->gpr[instruction->rs] / (int32_t)cpu->gpr[instruction->rt];
	cpu->lo = (uint64_t)(int64_t)q;
	int32_t r = (int32_t)cpu->gpr[instruction->rs] % (int32_t)cpu->gpr[instruction->rt];
	cpu->hi = (uint64_t)(int64_t)r;

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_divu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t q = (uint32_t)cpu->gpr[instruction->rs] / (uint32_t)cpu->gpr[instruction->rt];
	uint32_t r = (uint32_t)cpu->gpr[instruction->rs] % (uint32_t)cpu->gpr[instruction->rt];
	cpu->lo = (uint64_t)(int64_t)q;
	cpu->hi = (uint64_t)(int64_t)r;

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dmult(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t p = (int64_t)cpu->gpr[instruction->rs];
	int64_t d = (int64_t)cpu->gpr[instruction->rt];

#if defined(_WIN32)
	int64_t prod = p * d;
	cpu->lo = prod;
	cpu->hi = _umul128(p, d, &prod);
#elif defined (__GNUC__) || defined(__clang__)
	constexpr const __int128 prod = p * d;

	cpu->lo = (int64_t)prod->lo;
	cpu->hi = prod;
#endif
	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dmultu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t p = cpu->gpr[instruction->rs];
	uint64_t d = cpu->gpr[instruction->rt];

#if defined(_WIN32)
	uint64_t prod = p * d;
	cpu->lo = prod;
	cpu->hi = _umul128(p, d, &prod);
#elif defined (__GNUC__) || defined(__clang__)
	constexpr const unsigned __int128 prod = p * d;

	cpu->lo = (uint64_t)prod->lo;
	cpu->hi = prod;
#endif
	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_drotr(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result;

	if (s == 0u) {
		result = value;
	}
	else {
		result = (value >> s) || (value << (64u - s));
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_drotr32(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t s = instruction->shamt + 32u;

	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = (value >> s) || (value << (64u - s));

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_drotrv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t value = cpu->gpr[instruction->rt];

	uint32_t s = (uint32_t)(cpu->gpr[instruction->rs] & UINT64_C(0x3F));

	uint64_t result;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = value;
	}

	if (s == 0u) {
		result = value;
	}
	else {
		result = (value >> s) || (value << (64u - s));
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsll(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	
	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = value << s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsll32(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t s = instruction->shamt + 32u;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = value << (s + 32u);

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsllv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t value = cpu->gpr[instruction->rt];

	uint32_t s = (uint32_t)(cpu->gpr[instruction->rs] & UINT64_C(0x3F));

	uint64_t result = value << s;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsra(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = instruction->shamt;

	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsra32(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = instruction->shamt + 32u;

	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsrav(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	
	uint32_t s = (uint32_t)cpu->gpr[instruction->rs];
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsrl(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsrl32(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = instruction->shamt + 32u;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsrlv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t s = (uint32_t)cpu->gpr[instruction->rs];
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t result = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsub(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	uint64_t temp = v1 - v2;

	if (temp > UINT64_MAX || temp < UINT64_MAX) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = temp;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_dsubu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	uint64_t result = v1 - v2;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = result;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ehb(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO IN FUTURE!!!!!
		Now we haven't the pipeline for release the issue behavior on a pipelined processor by stopping execution until all execu-
		tion hazards have been cleared. Other than those that might be created as a consequence of setting StatusCU0, there
		are no execution hazards visible to an unprivileged program running in User Mode. It's been in future;

		Also when been that JALR.HB, JR.HB, and ERET instructions
		- JALR.HB;
		- JR.HB;
		- ERET;
	*/

	// ClearExecutionHazards();

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jalr(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t temp = cpu->gpr[instruction->rs];

	uint64_t pc_ok = cpu->pc + UINT64_C(8);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = pc_ok;
	}

	/* TODO 
		While compressed ISA does not result in:

		Config1_CA = 0

		Only when been COP0, but...COP0, COP1, COP2 etc...I will implement it for Vulkan itself
	*/

	/*if (!MIPS64_ISA_MODE_COMPRESSED) {
		cpu->pc = temp;
	}
	else {
		...(temp & ~UINT64_C(1));
	}*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jalr_hb(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t temp = cpu->gpr[instruction->rs];
	
	uint64_t pc_ok = cpu->pc + UINT64_C(8);

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = pc_ok;
	}

	/* TODO
		While compressed ISA does not result in:

		Config1_CA = 0

		Only when been COP0, but...COP0, COP1, COP2 etc...I will implement it for Vulkan itself
	*/

	/*if (!MIPS64_ISA_MODE_COMPRESSED) {
		cpu->pc = temp;
	}
	else {
		...
	}*/

	/* TODO
		ClearHazards();

		Now we haven't the pipeline for release the issue behavior on a pipelined processor by stopping execution until all execu-
		tion hazards have been cleared. Other than those that might be created as a consequence of setting StatusCU0, there
		are no execution hazards visible to an unprivileged program running in User Mode. It's been in future;
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jalr_hb(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t temp = cpu->gpr[instruction->rs];

	uint64_t pc_ok = cpu->pc + UINT64_C(8);

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = pc_ok;
	}

	/* TODO
		While compressed ISA does not result in:

		Config1_CA = 0

		Only when been COP0, but...COP0, COP1, COP2 etc...I will implement it for Vulkan itself
	*/

	/*if (!MIPS64_ISA_MODE_COMPRESSED) {
		cpu->pc = temp;
	}
	else {
		...
	}*/

	/* TODO
		ClearHazards();

		Now we haven't the pipeline for release the issue behavior on a pipelined processor by stopping execution until all execu-
		tion hazards have been cleared. Other than those that might be created as a consequence of setting StatusCU0, there
		are no execution hazards visible to an unprivileged program running in User Mode. It's been in future;
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jr(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t temp = cpu->gpr[instruction->rs];

	/* TODO 
		I+1:if Config1CA = 0 then
			PC ← temp
		else
			PC ← tempGPRLEN-1..1 || 0
			ISAMode ← temp0
		endif
	*/

	/* TODO
		While compressed ISA does not result in:

		Config1_CA = 0

		Only when been COP0, but...COP0, COP1, COP2 etc...I will implement it for Vulkan itself
	*/

	/*if (!MIPS64_ISA_MODE_COMPRESSED) {
		cpu->pc = temp;
	}
	else {
		...
	}*/

	/* TODO
		ClearHazards();

		Now we haven't the pipeline for release the issue behavior on a pipelined processor by stopping execution until all execu-
		tion hazards have been cleared. Other than those that might be created as a consequence of setting StatusCU0, there
		are no execution hazards visible to an unprivileged program running in User Mode. It's been in future;
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_jr_hb(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	/*
	*	Example: Clearing hazards due to an ASID change
	*	Routine called to modify ASID and return with the new
	*	mapping established.
	*
	*	a0 = New ASID to establish
	*	mfc0 v0, C0_EntryHi			- Read current ASID 
	*	li v1, ~M_EntryHiASID		- Get negative mask for field 
	*	and v0, v0, v1 Clear out current ASID value 
	*	or v0, v0, a0 OR in new ASID value 
	*	mtc0 v0, C0_EntryHi Rewrite EntryHi with new ASID 
	*	jr.hb ra Return, clearing the hazard
	*	nop
	*	Example : Making a write to the instruction stream visible
	*	
	*	Routine called after new instructions are written to
	*	make them visible and return with the hazards cleared.
	*	
	*	{ Synchronize the caches - see the SYNCI and CACHE instructions }
	*		sync  Force memory synchronization 
	*	jr.hb ra  Return, clearing the hazard 
	*	nop
	*	Example : Clearing instruction hazards in - line
	*	la AT, 10f
	*	jr.hb AT Jump to next instruction, clearing 
	*	nop  hazards 
	*/
	
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t temp = cpu->gpr[instruction->rs];

	/* TODO
		I+1:if Config1CA = 0 then
				PC ← temp
			else
				PC ← tempGPRLEN-1..1 || 0
				ISAMode ← temp0
			endif
	*/

	/* TODO
		While compressed ISA does not result in:

		Config1_CA = 0

		Only when been COP0, but...COP0, COP1, COP2 etc...I will implement it for Vulkan itself
	*/

	/*if (!MIPS64_ISA_MODE_COMPRESSED) {
		cpu->pc = temp;
	}
	else {
		...
	}*/

	/* TODO
		ClearHazards();

		Now we haven't the pipeline for release the issue behavior on a pipelined processor by stopping execution until all execu-
		tion hazards have been cleared. Other than those that might be created as a consequence of setting StatusCU0, there
		are no execution hazards visible to an unprivileged program running in User Mode. It's been in future;
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);
	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mfhi(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (!instruction->rd) {
		UNPREDICTABLE;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = cpu->hi;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mflo(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (!instruction->rd) {
		UNPREDICTABLE;
	}

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = cpu->lo;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mflo(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		LATER NEED BEEN RELEASE for the FPU
		Format: MOVF rd, rs, cc
		Description: if FPConditionCode(cc) = 0 then GPR[rd] ← GPR[rs]
		If the floating point condition code specified by CC is zero, then the contents of GPR rs are placed into GPR rd.
		Restrictions:
		Operation:
		if FPConditionCode(cc) = 0 then
			GPR[rd] ← GPR[rs]
		endif
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_movn(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (cpu->gpr[instruction->rt] != 0u) {
		cpu->gpr[instruction->rt] = cpu->gpr[instruction->rs];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mflo(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		LATER NEED BEEN RELEASE for the FPU
		Format: MOVF rd, rs, cc
		Description: if FPConditionCode(cc) = 0 then GPR[rd] ← GPR[rs]
		If the floating point condition code specified by CC is zero, then the contents of GPR rs are placed into GPR rd.
		Restrictions:
		Operation:
		if FPConditionCode(cc) = 0 then
			GPR[rd] ← GPR[rs]
		endif
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_movn(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (cpu->gpr[instruction->rt] != 0u) {
		cpu->gpr[instruction->rt] = cpu->gpr[instruction->rs];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_movci(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	/* TODO
		LATER NEED BEEN RELEASE for the FPU
		Format: MOVT rd, rs, cc
		Description: if FPConditionCode(cc) = 1 then GPR[rd] ← GPR[rs]
		Restrictions:
		Operation:
		if FPConditionCode(cc) = 1 then
		GPR[rd] ← GPR[rs]
		endif
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_movz(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (cpu->gpr[instruction->rt] != 0) {
		MIPS64_STATUS_INTERNAL_ERROR;
	}

	if (cpu->gpr[instruction->rt] == 0) {
		cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mthi(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (cpu->hi != 0u) {
		cpu->hi = cpu->gpr[instruction->rs];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mtlo(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (cpu->lo != 0u) {
		cpu->lo = cpu->gpr[instruction->rs];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mul(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t v1 = (uint32_t)cpu->gpr[instruction->rs];
	uint32_t v2 = (uint32_t)cpu->gpr[instruction->rt];

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint64_t temp = v1 * v2;

	if (instruction->rd != 0) {
		cpu->gpr[instruction->rd] = sign_extension(temp);
	}

	if (cpu->hi) {
		UNPREDICTABLE;
	}
	else if (cpu->lo) {
		UNPREDICTABLE;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_mult(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t v1 = (uint64_t)(int64_t)(uint32_t)(int32_t)cpu->gpr[instruction->rs];
	uint32_t v2 = (uint64_t)(int64_t)(uint32_t)(int32_t)cpu->gpr[instruction->rt];

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	int64_t prod = (uint64_t)(int64_t)cpu->hi & (uint64_t)(int64_t)cpu->lo;

	if (prod != 0) {
		prod = v1 * v2;
	}

	cpu->lo = (int32_t)sign_extension(prod);
	cpu->hi = sign_extension(prod);

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_multu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t v1 = (uint64_t)(int64_t)(uint32_t)cpu->gpr[instruction->rs];
	uint32_t v2 = (uint64_t)(int64_t)(uint32_t)cpu->gpr[instruction->rt];

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint64_t prod = cpu->hi & cpu->lo;

	if (prod != 0) {
		prod = v1 * v2;
	}

	cpu->lo = (uint32_t)sign_extension(prod);
	cpu->hi = sign_extension(prod);

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_nor(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = ~(cpu->gpr[instruction->rs] | cpu->gpr[instruction->rt]);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_or(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs] | cpu->gpr[instruction->rt];
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_ori(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = cpu->gpr[instruction->rs] | zero_extend(instruction->immediate);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

// TODO PAUSE
static Mips64Status mips64_execute_pause(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}
	
	/* TODO
		ArchitectureRevision() < 2) and (Config3SM = 0) in if-statement
	*/

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_rotr(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if(cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = instruction->shamt;
	uint32_t value = (uint32_t)cpu->gpr[instruction->rt];

	uint64_t temp = rotate_right32(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_rotrv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t v1 = cpu->gpr[instruction->rt];
	uint32_t s = cpu->gpr[instruction->rs];

	uint64_t temp = rotate_right32(v1, s);

	if (NotWordValue(cpu->gpr[instruction->rt]) == 0) {
		UNPREDICTABLE;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sll(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t value = cpu->gpr[instruction->rt];
	uint32_t s = instruction->shamt;

	uint64_t temp = value << s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sllv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint32_t value = cpu->gpr[instruction->rt];
	uint32_t s = cpu->gpr[instruction->rs];

	uint64_t temp = value << s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sltu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];


	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = (v1 < v2) ? UINT64_C(1) : UINT64_C(0);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sra(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sra(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_srav(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = cpu->gpr[instruction->rs];
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = arithmetic_shift_right64(value, s);

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_srl(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = instruction->shamt;
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_srlv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = cpu->gpr[instruction->rs];
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_srlv(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = cpu->gpr[instruction->rs];
	uint64_t value = cpu->gpr[instruction->rt];

	uint64_t temp = value >> s;

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sub(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	int32_t s = (int32_t)cpu->gpr[instruction->rs];
	int64_t value = (int64_t)cpu->gpr[instruction->rt];

	int64_t temp = value - s;

	if (INT64_MAX < temp || temp > INT64_MAX) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_subu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (NotWordValue(cpu->gpr[instruction->rs]) || NotWordValue(cpu->gpr[instruction->rt])) {
		UNPREDICTABLE;
	}

	uint32_t s = (int32_t)cpu->gpr[instruction->rs];
	uint64_t value = (int64_t)cpu->gpr[instruction->rt];

	uint64_t temp = value - s;

	if (UINT64_MAX < temp || temp > UINT64_MAX) {
		return MIPS64_STATUS_INTEGER_OVERFLOW;
	}

	if (instruction->rd != 0u) {
		cpu->gpr[instruction->rd] = sign_extend32(temp);
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_sync(Mips64CPU* cpu, const Mips64Decoded* instruction, const Mips64Sync* stype) {
	if (cpu == NULL || instruction == NULL || stype == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint8_t stype = instruction->shamt & 0x1Fu;

	Mips64Status status = SyncOperation(stype);

	if (status != MIPS64_STATUS_OK) {
		return status;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_syscall(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	return MIPS64_STATUS_SYSTEMCALL;
}


static Mips64Status mips64_execute_teq(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	if (v1 == v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_tge(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t v1 = cpu->gpr[instruction->rs];
	int64_t v2 = cpu->gpr[instruction->rt];

	if (v1 >= v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_tgeu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	if (v1 >= v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_tlt(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t v1 = cpu->gpr[instruction->rs];
	int64_t v2 = cpu->gpr[instruction->rt];

	if (v1 < v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = INT64_C(0);
	cpu->pc += INT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_tltu(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	uint64_t v1 = cpu->gpr[instruction->rs];
	uint64_t v2 = cpu->gpr[instruction->rt];

	if (v1 < v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

static Mips64Status mips64_execute_tne(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	int64_t v1 = cpu->gpr[instruction->rs];
	int64_t v2 = cpu->gpr[instruction->rt];

	if (v1 != v2) {
		return MIPS64_STATUS_TRAP;
	}

	cpu->gpr[0] = UINT64_C(0);
	cpu->pc += UINT64_C(4);

	return MIPS64_STATUS_OK;
}

Mips64Status mips64_function_special(Mips64CPU* cpu, const Mips64Decoded* instruction, const Mips64Sync stype) {
	switch (instruction->function) {
	case MIPS64_FUNCT_SLL:
		/*
		 SLL $0,$0,0 -> NOP
         * SLL $0,$0,1 -> SSNOP
             * SLL $0,$0,3 -> EHB
		*/
		if (instruction->rs == 0u && instruction->rs == 0u && instruction->rs == 0u) {
			switch (instruction->shamt) {
			case 1:
				return mips64_execute_nop(cpu, instruction);
			case 2:
				return mips64_execute_ssnop(cpu, instruction);
			case 3:
				return mips64_execute_ehb(cpu, instruction);
			default:
				printf("Cannot find this instruction: ", instruction);
				break;
			}
		}
		return mips64_execute_sll(cpu, instruction);
	case MIPS64_FUNCT_SRL:
		return mips64_execute_srl(cpu, instruction);

	case MIPS64_FUNCT_SRA:
		return mips64_execute_sra(cpu, instruction);

	case MIPS64_FUNCT_SLLV:
		return mips64_execute_sllv(cpu, instruction);

	case MIPS64_FUNCT_SRLV:
		return mips64_execute_srlv(cpu, instruction);

	case MIPS64_FUNCT_SRAV:
		return mips64_execute_srav(cpu, instruction);

	case MIPS64_FUNCT_JR:
		if ((instruction->shamt & 0x10u) != 0u) {
			return mips64_execute_jr_hb(cpu, instruction);
		}

		return mips64_execute_jr(cpu, instruction);

	case MIPS64_FUNCT_JALR:
		if ((instruction->shamt & 0x10u) != 0u) {
			return mips64_execute_jalr_hb(cpu, instruction);
		}

		return mips64_execute_jalr(cpu, instruction);

	case MIPS64_FUNCT_MOVZ:
		return mips64_execute_movz(cpu, instruction);

	case MIPS64_FUNCT_MOVN:
		return mips64_execute_movn(cpu, instruction);

	case MIPS64_FUNCT_SYSCALL:
		return mips64_execute_syscall(cpu, instruction);

	case MIPS64_FUNCT_BREAK:
		return mips64_execute_break(cpu, instruction);

	case MIPS64_FUNCT_SYNC:
		return mips64_execute_sync(cpu, instruction, stype);

	case MIPS64_FUNCT_MFHI:
		return mips64_execute_mfhi(cpu, instruction);

	case MIPS64_FUNCT_MTHI:
		return mips64_execute_mthi(cpu, instruction);

	case MIPS64_FUNCT_MFLO:
		return mips64_execute_mflo(cpu, instruction);

	case MIPS64_FUNCT_MTLO:
		return mips64_execute_mtlo(cpu, instruction);

	case MIPS64_FUNCT_DSLLV:
		return mips64_execute_dsllv(cpu, instruction);

	case MIPS64_FUNCT_DSRLV:
		if ((instruction->shamt & 0x01u) != 0u) {
			return mips64_execute_drotrv(cpu, instruction);
		}

		return mips64_execute_dsrlv(cpu, instruction);

	case MIPS64_FUNCT_DSRAV:
		return mips64_execute_dsrav(cpu, instruction);

	case MIPS64_FUNCT_MULT:
		return mips64_execute_mult(cpu, instruction);

	case MIPS64_FUNCT_MULTU:
		return mips64_execute_multu(cpu, instruction);

	case MIPS64_FUNCT_DIV:
		return mips64_execute_div(cpu, instruction);

	case MIPS64_FUNCT_DIVU:
		return mips64_execute_divu(cpu, instruction);

	case MIPS64_FUNCT_DMULT:
		return mips64_execute_dmult(cpu, instruction);

	case MIPS64_FUNCT_DMULTU:
		return mips64_execute_dmultu(cpu, instruction);

	case MIPS64_FUNCT_DDIV:
		return mips64_execute_ddiv(cpu, instruction);

	case MIPS64_FUNCT_DDIVU:
		return mips64_execute_ddivu(cpu, instruction);

	case MIPS64_FUNCT_ADD:
		return mips64_execute_add(cpu, instruction);

	case MIPS64_FUNCT_ADDU:
		return mips64_execute_addu(cpu, instruction);

	case MIPS64_FUNCT_SUB:
		return mips64_execute_sub(cpu, instruction);

	case MIPS64_FUNCT_SUBU:
		return mips64_execute_subu(cpu, instruction);

	case MIPS64_FUNCT_AND:
		return mips64_execute_and(cpu, instruction);

	case MIPS64_FUNCT_OR:
		return mips64_execute_or(cpu, instruction);

	case MIPS64_FUNCT_XOR:
		return mips64_execute_xor(cpu, instruction);

	case MIPS64_FUNCT_NOR:
		return mips64_execute_nor(cpu, instruction);

	case MIPS64_FUNCT_SLT:
		return mips64_execute_slt(cpu, instruction);

	case MIPS64_FUNCT_SLTU:
		return mips64_execute_sltu(cpu, instruction);

	case MIPS64_FUNCT_DADD:
		return mips64_execute_dadd(cpu, instruction);

	case MIPS64_FUNCT_DADDU:
		return mips64_execute_daddu(cpu, instruction);

	case MIPS64_FUNCT_DSUB:
		return mips64_execute_dsub(cpu, instruction);

	case MIPS64_FUNCT_DSUBU:
		return mips64_execute_dsubu(cpu, instruction);

	case MIPS64_FUNCT_TGE:
		return mips64_execute_tge(cpu, instruction);

	case MIPS64_FUNCT_TGEU:
		return mips64_execute_tgeu(cpu, instruction);

	case MIPS64_FUNCT_TLT:
		return mips64_execute_tlt(cpu, instruction);

	case MIPS64_FUNCT_TLTU:
		return mips64_execute_tltu(cpu, instruction);

	case MIPS64_FUNCT_TEQ:
		return mips64_execute_teq(cpu, instruction);

	case MIPS64_FUNCT_TNE:
		return mips64_execute_tne(cpu, instruction);

	case MIPS64_FUNCT_DSLL:
		return mips64_execute_dsll(cpu, instruction);

	case MIPS64_FUNCT_DSRL:
		if (instruction->rs == 1u) {
			return mips64_execute_drotr(cpu, instruction);
		}

		return mips64_execute_dsrl(cpu, instruction);

	case MIPS64_FUNCT_DSRA:
		return mips64_execute_dsra(cpu, instruction);

	case MIPS64_FUNCT_DSLL32:
		return mips64_execute_dsll32(cpu, instruction);

	case MIPS64_FUNCT_DSRL32:
		if (instruction->rs == 1u) {
			return mips64_execute_drotr32(cpu, instruction);
		}

		return mips64_execute_dsrl32(cpu, instruction);

	case MIPS64_FUNCT_DSRA32:
		return mips64_execute_dsra32(cpu, instruction);

	default:
		return MIPS64_STATUS_NOT_IMPLEMENTED;
	}
}

Mips64Status mips64_cpu_execute(Mips64CPU* cpu, const Mips64Decoded* raw_instruction, const Memory* memory, const Mips64Sync* stype) {
	if (cpu == NULL || raw_instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	if (raw_instruction->raw == UINT32_C(0)) {
		return mips64_execute_nop(cpu, raw_instruction);
	}

	switch (raw_instruction->opcode) {
		case MIPS64_OPCODE_SPECIAL:
			return mips64_function_special(cpu, raw_instruction, stype);
		case MIPS64_OPCODE_J: 
			return mips64_execute_j(cpu, raw_instruction);
		case MIPS64_OPCODE_JAL:
			return mips64_execute_jal(cpu, raw_instruction);
		case MIPS64_OPCODE_BEQ:
			return mips64_execute_beq(cpu, raw_instruction);
		case MIPS64_OPCODE_BNE: 
			return mips64_execute_bne(cpu, raw_instruction);
		case MIPS64_OPCODE_BLEZ:
			return mips64_execute_blez(cpu, raw_instruction);
		case MIPS64_OPCODE_BGTZ:
			return mips64_execute_bgtz(cpu, raw_instruction);
		case MIPS64_OPCODE_ADDI:
			return mips64_execute_addi(cpu, raw_instruction);
		case MIPS64_OPCODE_ADDIU:
			return mips64_execute_addiu(cpu, raw_instruction);
		case MIPS64_OPCODE_SLTI:
			return mips64_execute_slti(cpu, raw_instruction);
		case MIPS64_OPCODE_SLTIU:
			return mips64_execute_sltiu(cpu, raw_instruction);
		case MIPS64_OPCODE_ANDI:
			return mips64_execute_andi(cpu, raw_instruction);
		case MIPS64_OPCODE_ORI:
			return mips64_execute_ori(cpu, raw_instruction);
		case MIPS64_OPCODE_XORI:
			return mips64_execute_xori(cpu, raw_instruction);
		case MIPS64_OPCODE_LUI:
			return mips64_execute_lui(cpu, raw_instruction);
		/*case MIPS64_OPCODE_COP0:
		case MIPS64_OPCODE_COP1:
		case MIPS64_OPCODE_COP2:*/
		// case MIPS64_OPCODE_COP1X:
		case MIPS64_OPCODE_BEQL:
			return mips64_execute_beql(cpu, raw_instruction);
		case MIPS64_OPCODE_BNEL: 
			return mips64_execute_bnel(cpu, raw_instruction);
		case MIPS64_OPCODE_BLEZL: 
			return mips64_execute_blezl(cpu, raw_instruction);
		case MIPS64_OPCODE_BGTZL:
			return mips64_execute_bgtzl(cpu, raw_instruction);
		case MIPS64_OPCODE_DADDI:
			return mips64_execute_daddi(cpu, raw_instruction);
		case MIPS64_OPCODE_DADDIU:
			return mips64_execute_daddiu(cpu, raw_instruction);
		case MIPS64_OPCODE_LDL:
			return mips64_execute_ldl(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LDR:
			return mips64_execute_ldr(cpu, raw_instruction, memory);
		// case SPECIAL2
		case MIPS64_OPCODE_JALX:
			return mips64_execute_jalx(cpu, raw_instruction);
		// case SPECIAL 3   
		case MIPS64_OPCODE_LB:
			return mips64_execute_lb(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LH:
			return mips64_execute_lh(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LWL:
			return mips64_execute_lwl(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LW:
			return mips64_execute_lw(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LBU:
			return mips64_execute_lbu(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LHU:
			return mips64_execute_lhu(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LWR:
			return mips64_execute_lwr(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LWU:
			return mips64_execute_lwu(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SB:
			return mips64_execute_sb(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SH:
			return mips64_execute_sh(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SW:
			return mips64_execute_sw(cpu, raw_instruction);
		case MIPS64_OPCODE_SDL:
			return mips64_execute_sdl(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SDR:
			return mips64_execute_sdr(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SWR:
			return mips64_execute_swr(cpu, raw_instruction, memory);
		// case MIPS64_OPCODE_CACHE		= 0x2F,
		/* TODO case MIPS64_OPCODE_LL:
			return mips64_execute_ll(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LWC1:
			return mips64_execute_lwc1(cpu, raw_instruction);
		case MIPS64_OPCODE_LWC2:
			return mips64_execute_lwc2(cpu, raw_instruction);*/
		/* TODO case MIPS64_OPCODE_PREF:
			return mips64_execute_jal(cpu, raw_instruction);*/
		case MIPS64_OPCODE_LLD:
			return mips64_execute_lld(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LDC1:
			return mips64_execute_ldc1 (cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LDC2:
			return mips64_execute_ldc2(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_LD:
			return mips64_execute_ld(cpu, raw_instruction, memory);
		/*TODO case MIPS64_OPCODE_SC:
			return mips64_execute_sc(cpu, raw_instruction);
		case MIPS64_OPCODE_SWC1:
			return mips64_execute_swc1(cpu, raw_instruction);
		case MIPS64_OPCODE_SWC2:
			return mips64_execute_swc2(cpu, raw_instruction);*/
		case MIPS64_OPCODE_SCD:
			return mips64_execute_scd(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SDC1:
			return mips64_execute_sdc1(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SDC2:
			return mips64_execute_sdc2(cpu, raw_instruction, memory);
		case MIPS64_OPCODE_SD:
			return mips64_execute_sd(cpu, raw_instruction, memory);
		default:
			return MIPS64_STATUS_NOT_IMPLEMENTED;
	}
}

static Mips64Status mips64_cpu_syscall(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	return MIPS64_STATUS_SYSTEMCALL;
}

static Mips64Status mips64_execute_break(Mips64CPU* cpu, const Mips64Decoded* instruction) {
	if (cpu == NULL || instruction == NULL) {
		return MIPS64_STATUS_INVALID_ARGUMENT;
	}

	return MIPS64_STATUS_BREAKPOINT;
}
