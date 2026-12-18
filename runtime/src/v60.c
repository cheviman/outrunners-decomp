/**
 *    Name:        v60.c
 *    Description: V60 runtime for the generated code: processor status, the frame loop and its
 *                 interrupts, the tasks they swap, calls through computed addresses and the multi-step
 *                 instructions
 *    Version:     0.1.0
 *    Created:     11-10-2026
 *    Modified:    02-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Behavior follows MAME's V60 core (src/devices/cpu/v60/v60.cpp, op12.hxx, op7a.hxx;
 *    Farfetch'd, R. Belmont) and the frame timing of tools/core/system32/reference/s32ref.cpp.
 */
#include "v60/cpu.h"
#include "v60/ops.h"
#include "v60/code.h"
#include "host/tasks.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

v60_cpu cpu;
void (*program_frame_done)(void);

/* ---- processor status word (v60ReadPSW / v60WritePSW / v60_update_psw_for_exception) ---- */

static void save_stack(void)
{
	if (cpu.psw & V60_PSW_IS)
		cpu.reg[V60_ISP] = cpu.reg[V60_SP];
	else
		cpu.reg[V60_L0SP + ((cpu.psw >> 24) & 3)] = cpu.reg[V60_SP];
}

static void reload_stack(void)
{
	if (cpu.psw & V60_PSW_IS)
		cpu.reg[V60_SP] = cpu.reg[V60_ISP];
	else
		cpu.reg[V60_SP] = cpu.reg[V60_L0SP + ((cpu.psw >> 24) & 3)];
}

uint32_t v60_read_psw(void)
{
	cpu.psw = (cpu.psw & 0xfffffff0u) | cpu.z | (cpu.s << 1) | (cpu.ov << 2) | (cpu.cy << 3);
	return cpu.psw;
}

void v60_write_psw(uint32_t value)
{
	/* switching between the interrupt stack and a level stack, or between levels, swaps SP */
	const bool switch_stack = ((value ^ cpu.psw) & V60_PSW_IS)
		|| (!(cpu.psw & V60_PSW_IS) && ((value ^ cpu.psw) & 0x03000000u));

	if (switch_stack)
		save_stack();
	cpu.psw = value;
	cpu.z = value & 1;
	cpu.s = (value >> 1) & 1;
	cpu.ov = (value >> 2) & 1;
	cpu.cy = (value >> 3) & 1;
	if (switch_stack)
		reload_stack();
}

void v60_load_privileged(uint32_t number, uint32_t value)
{
	/* LDPR: privileged registers 0-28 live at 36-64; MAME stops on anything else */
	if (number > 28)
	{
		fprintf(stderr, "LDPR to privileged register %u (frame %llu)\n", number, (unsigned long long)cpu.frame);
		exit(3);
	}
	cpu.reg[36 + number] = value;
}

uint32_t v60_read_privileged(uint32_t number)
{
	/* STPR: privileged registers 0-28 live at 36-64; MAME stops on anything else */
	if (number > 28)
	{
		fprintf(stderr, "STPR from privileged register %u (frame %llu)\n", number, (unsigned long long)cpu.frame);
		exit(3);
	}
	return cpu.reg[36 + number];
}

void v60_search_bytes(uint32_t address, uint32_t length, uint8_t value, bool until_equal)
{
	uint32_t index;

	for (index = 0; index < length; index++)
		if ((mem_read8(address + index) == value) == until_equal)
			break;
	cpu.reg[28] = address + index;
	cpu.reg[27] = index;
}

static uint32_t enter_exception(bool interrupt, uint32_t level)
{
	const uint32_t old_psw = v60_read_psw();
	uint32_t psw = old_psw;

	psw &= ~(3u << 24);
	psw |= level << 24;
	psw &= ~((1u << 18) | (1u << 16) | (1u << 27) | (1u << 17) | (1u << 29));
	if (interrupt)
		psw |= V60_PSW_IS;
	psw |= 1u << 31;
	v60_write_psw(psw);
	return old_psw;
}

/* ---- tasks ---- */

/* The game runs tasks on stacks of their own, and its interrupt handler swaps them: it returns into
   another task (OutRunners, 03F5FC). Each task's C runs on a native stack of its own too; a task the
   handler leaves waits for a handler to return into it again: to the place it was interrupted at, with
   its own stack pointer back */
#define MAX_TASKS 8

typedef struct
{
	uint32_t pc;
	uint32_t sp;
	host_task *task;
} waiting_task;

static waiting_task waiting[MAX_TASKS];
static size_t waiting_count;
static host_task *main_task;

/* the last call that came back past its caller (v60_returned_to) */
static uint32_t past_from;
static uint32_t past_expected;
static uint32_t past_to;

static void run_task(void)
{
	/* a task the handler returns into for the first time starts there (OutRunners: its first frame, at
	   000C98, returns to 0006B0) */
	const uint32_t start = cpu.pc;

	v60_call(start);
	fprintf(stderr, "The task started at %06X came to its end at %06X (frame %llu)\n", start & 0xffffff,
		cpu.pc & 0xffffff, (unsigned long long)cpu.frame);
	if (past_to)
		fprintf(stderr, "The last call that came back past its caller: from %06X, to %06X instead of %06X\n",
			past_from & 0xffffff, past_to & 0xffffff, past_expected & 0xffffff);
	exit(3);
}

static void switch_task(uint32_t resume, uint32_t sp)
{
	host_task *next = NULL;
	size_t index;

	for (index = 0; index < waiting_count; index++)
		if (waiting[index].pc == cpu.pc && waiting[index].sp == cpu.reg[V60_SP])
			break;
	if (index < waiting_count)
	{
		next = waiting[index].task;
		waiting[index] = waiting[--waiting_count];
	}
	else
		next = host_task_create(run_task);
	if (waiting_count == MAX_TASKS)
	{
		fprintf(stderr, "More than %d tasks wait (frame %llu)\n", MAX_TASKS, (unsigned long long)cpu.frame);
		exit(3);
	}
	waiting[waiting_count].pc = resume;
	waiting[waiting_count].sp = sp;
	waiting[waiting_count].task = host_task_current();
	waiting_count++;
	host_task_switch(next);
}

/* ---- interrupts ---- */

static void take_interrupt(uint32_t resume)
{
	/* the interrupt cycle asks the controller for its vector, as MAME's v60_try_irq does */
	const uint32_t vector = s32_irq_acknowledge() + 0x40u;
	const uint32_t sp = cpu.reg[V60_SP];
	const uint32_t old_psw = enter_exception(true, 0);
	uint32_t handler;

	cpu.interrupts++;
	push32(old_psw);
	push32(resume);
	handler = mem_read32((cpu.reg[V60_SBR] & ~0xfffu) + vector * 4);
	v60_call(handler);
	/* a handler that returns into another task: this one goes on when one returns into it */
	if (cpu.pc != resume || cpu.reg[V60_SP] != sp)
		switch_task(resume, sp);
}

/* ---- the frame loop ---- */

void v60_frame_wait(uint32_t frame_ready)
{
	if (mem_read8(frame_ready) == 0)
		s32_wait();
}

void v60_take_interrupts(uint32_t resume)
{
	/* MAME's core checks the line after every instruction; a handler that leaves another source
	   pending returns into the next one */
	while (cpu.irq_line && (cpu.psw & V60_PSW_IE))
		take_interrupt(resume);
}

void v60_frame_end(void)
{
	cpu.frame++;
	if (program_frame_done)
		program_frame_done();
}

/* ---- the program as a port runs it (s32/program.h) ---- */

void program_reset(void)
{
	v60_reset();
}

void program_reset_cpu(void)
{
	const uint64_t frame = cpu.frame;

	v60_reset();
	cpu.frame = frame;
}

void program_run(void)
{
	/* the program's first task runs on a stack of its own, like the ones it starts later; the port's
	   stays apart, for program_stop to go back to */
	waiting_count = 0;
	main_task = host_task_main();
	host_task_switch(host_task_create(run_task));
}

void program_stop(void)
{
	host_task_switch(main_task);
}

void program_irq_line(bool asserted)
{
	cpu.irq_line = asserted;
}

uint64_t program_frames(void)
{
	return cpu.frame;
}

uint64_t program_state_hash(void)
{
	return s32_state_hash();
}

uint32_t program_interrupts(void)
{
	return cpu.interrupts;
}

/* ---- calls and jumps through computed addresses ---- */

static const v60_code_entry *find_code(uint32_t address)
{
	const uint32_t key = address & 0xffffff;
	size_t low = 0;
	size_t high = v60_code_entry_count;

	while (low < high)
	{
		const size_t middle = (low + high) / 2;
		if (v60_code_entries[middle].address < key)
			low = middle + 1;
		else
			high = middle;
	}
	return low < v60_code_entry_count && v60_code_entries[low].address == key ? &v60_code_entries[low] : NULL;
}

void v60_call(uint32_t address)
{
	const v60_code_entry *code = find_code(address);

	if (code)
	{
		code->function();
		return;
	}
	fprintf(stderr, "No translated code starts at %06X (frame %llu)\n", address & 0xffffff,
		(unsigned long long)cpu.frame);
	exit(3);
}

void v60_jump(uint32_t address)
{
	const v60_code_entry *code = find_code(address);

	if (code)
		code->function();
	else
		cpu.pc = address;
}

bool v60_returned_to(uint32_t expected, uint32_t from)
{
	if (cpu.pc == expected)
		return true;
	past_from = from;
	past_expected = expected;
	past_to = cpu.pc;
	return false;
}

void v60_unknown_jump(uint32_t address, uint32_t from)
{
	fprintf(stderr, "Jump from %06X to %06X has no translated target (frame %llu)\n",
		from & 0xffffff, address & 0xffffff, (unsigned long long)cpu.frame);
	exit(3);
}

/* ---- setup ---- */

void v60_reset(void)
{
	memset(&cpu, 0, sizeof(cpu));
	cpu.reg[V60_PIR] = 0x00006000;
	cpu.reg[V60_SBR] = 0;
	cpu.reg[V60_SYCW] = 0x00000070;
	cpu.reg[V60_TKCW] = 0x0000e000;
	cpu.reg[V60_PSW2] = 0x0000f002;
	cpu.psw = V60_PSW_IS;
	cpu.pc = 0xfffffff0u;
}

/* ---- DIVX / DIVUX: 64-bit dividend in a register pair or in memory ---- */

static uint64_t load_pair(int reg, uint32_t address)
{
	if (reg >= 0)
		return ((uint64_t)cpu.reg[(reg + 1) & 0x3f] << 32) | cpu.reg[reg];
	return mem_read64(address);
}

static void store_pair(int reg, uint32_t address, uint32_t low, uint32_t high)
{
	if (reg >= 0)
	{
		cpu.reg[reg] = low;
		cpu.reg[(reg + 1) & 0x3f] = high;
	}
	else
	{
		mem_write32(address, low);
		mem_write32(address + 4, high);
	}
}

void v60_divx(uint32_t divisor, int destination_register, uint32_t destination_address)
{
	const int64_t dividend = (int64_t)load_pair(destination_register, destination_address);
	const int32_t by = (int32_t)divisor;
	int32_t quotient;
	int32_t remainder;

	if (by == 0)
	{
		fprintf(stderr, "V60 division by zero (frame %llu)\n", (unsigned long long)cpu.frame);
		exit(3);
	}
	quotient = (int32_t)(dividend / by);
	remainder = (int32_t)(dividend % by);
	cpu.s = ((uint32_t)quotient >> 31) & 1;
	cpu.z = quotient == 0;
	store_pair(destination_register, destination_address, (uint32_t)quotient, (uint32_t)remainder);
}

void v60_divux(uint32_t divisor, int destination_register, uint32_t destination_address)
{
	const uint64_t dividend = load_pair(destination_register, destination_address);
	uint32_t quotient;
	uint32_t remainder;

	if (divisor == 0)
	{
		fprintf(stderr, "V60 division by zero (frame %llu)\n", (unsigned long long)cpu.frame);
		exit(3);
	}
	quotient = (uint32_t)(dividend / divisor);
	remainder = (uint32_t)(dividend % divisor);
	cpu.s = (quotient >> 31) & 1;
	cpu.z = quotient == 0;
	store_pair(destination_register, destination_address, quotient, remainder);
}

/* ---- MOVCU / MOVCFU / MOVCD (op7a.hxx opMOVSTRUB/UH/DB/DH with bStop = 0); R26 is the fill value,
   R27 and R28 end up pointing past the last element moved ---- */

static uint32_t read_element(uint32_t address, int size)
{
	return size == 1 ? mem_read8(address) : mem_read16(address);
}

static void write_element(uint32_t address, uint32_t value, int size)
{
	if (size == 1)
		mem_write8(address, (uint8_t)value);
	else
		mem_write16(address, (uint16_t)value);
}

void v60_move_string(uint32_t source, uint32_t source_length, uint32_t dest, uint32_t dest_length,
                     int element_size, bool fill, bool downward)
{
	const uint32_t count = source_length < dest_length ? source_length : dest_length;
	const uint32_t step = (uint32_t)element_size;
	uint32_t i;

	if (!downward)
	{
		for (i = 0; i < count; i++)
			write_element(dest + i * step, read_element(source + i * step, element_size), element_size);
		cpu.reg[28] = source + i * step;
		cpu.reg[27] = dest + i * step;
		if (fill && source_length < dest_length)
		{
			for (; i < dest_length; i++)
				write_element(dest + i * step, cpu.reg[26], element_size);
			cpu.reg[27] = dest + i * step;
		}
		return;
	}

	for (i = 0; i < count; i++)
		write_element(dest + (count - i - 1) * step, read_element(source + (count - i - 1) * step, element_size), element_size);
	cpu.reg[28] = source + (source_length - i - 1) * step;
	cpu.reg[27] = dest + (dest_length - i - 1) * step;
	if (fill && source_length < dest_length)
	{
		/* MAME's byte and halfword versions differ here; the byte one offsets by the copied count */
		for (; i < dest_length; i++)
		{
			if (element_size == 1)
				write_element(dest + count + (dest_length - i - 1), cpu.reg[26], 1);
			else
				write_element(dest + (dest_length - i - 1) * step, cpu.reg[26], 2);
		}
		cpu.reg[27] = dest + (dest_length - i - 1) * step;
	}
}

/* ---- MOVBSD / MOVBSU (op7a.hxx): bit strings; offsets are already split into byte address + bit ---- */

void v60_move_bits_down(uint32_t source, uint32_t source_offset, uint32_t dest, uint32_t dest_offset, uint32_t length)
{
	uint8_t source_data;
	uint8_t dest_data;

	source_offset += length - 1;
	dest_offset += length - 1;
	source += source_offset / 8;
	dest += dest_offset / 8;
	source_offset &= 7;
	dest_offset &= 7;
	source_data = mem_read8(source);
	dest_data = mem_read8(dest);
	for (uint32_t i = 0; i < length; i++)
	{
		cpu.reg[28] = source;
		cpu.reg[27] = dest;
		dest_data &= (uint8_t)~(1u << dest_offset);
		dest_data |= (uint8_t)(((source_data >> source_offset) & 1) << dest_offset);
		if (source_offset == 0)
		{
			source_offset = 8;
			source--;
			source_data = mem_read8(source);
		}
		if (dest_offset == 0)
		{
			mem_write8(dest, dest_data);
			dest_offset = 8;
			dest--;
			dest_data = mem_read8(dest);
		}
		source_offset--;
		dest_offset--;
	}
	if (dest_offset != 7)
		mem_write8(dest, dest_data);
}

void v60_move_bits_up(uint32_t source, uint32_t source_offset, uint32_t dest, uint32_t dest_offset, uint32_t length)
{
	uint8_t source_data;
	uint8_t dest_data;

	source += source_offset / 8;
	dest += dest_offset / 8;
	source_offset &= 7;
	dest_offset &= 7;
	source_data = mem_read8(source);
	dest_data = mem_read8(dest);
	for (uint32_t i = 0; i < length; i++)
	{
		cpu.reg[28] = source;
		cpu.reg[27] = dest;
		dest_data &= (uint8_t)~(1u << dest_offset);
		dest_data |= (uint8_t)(((source_data >> source_offset) & 1) << dest_offset);
		source_offset++;
		dest_offset++;
		if (source_offset == 8)
		{
			source_offset = 0;
			source++;
			source_data = mem_read8(source);
		}
		if (dest_offset == 8)
		{
			mem_write8(dest, dest_data);
			dest_offset = 0;
			dest++;
			dest_data = mem_read8(dest);
		}
	}
	if (dest_offset != 0)
		mem_write8(dest, dest_data);
}
