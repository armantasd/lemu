#include<stdio.h>
#include<stdint.h>
#include<unistd.h>

typedef struct {
	uint8_t ab;
	uint8_t cd;
	uint16_t sp;
	uint16_t pc;
	uint8_t flags;
	uint16_t* callstack;
	uint8_t callptr;
} cpu;

uint8_t readReg(uint8_t reg, cpu* cpu);
void writeReg(uint8_t val, uint8_t reg, cpu* cpu);
void ao(uint8_t opt, uint8_t reg1, uint8_t reg2, cpu* cpu);
void lo(uint8_t opt, uint8_t reg1, uint8_t reg2, cpu* cpu);
void extension(uint8_t inst, cpu* cpu, uint16_t ptr, char* ram);
void toggleFlags(uint8_t res, cpu* cpu);
void memoryOp(uint8_t op, uint8_t reg, uint16_t ptr, cpu* cpu, char* ram);
void stackOp(uint8_t op, uint8_t reg, cpu* cpu, char* ram);

int main(int argc, char *argv[])
{
	// get args
	int options;
	char* ramfile_loc;
	while((options = getopt(argc, argv, "r:")) != -1)
	{
		switch(options)
		{
			case 'r': {
				ramfile_loc = optarg;
				break;
			}
		}
	}
	FILE* fptr = fopen(ramfile_loc, "r");
	char ram[2048];
	for(int i = 0; i < 2048; i++)
	{
		ram[i] = 0;
	}
	fread(ram, 1, 2048, fptr);
	cpu cpu0;
	// prep processor
	cpu0.ab = 0;
	cpu0.cd = 0;
	cpu0.sp = 0;
	cpu0.pc = 0;
	cpu0.flags = 0;
	uint16_t callstack[20];
	cpu0.callstack = callstack;
	// run
	while (true)
	{
		if (cpu0.pc >= 2048)
		{
			break;
		}
		uint8_t inst;
		if(cpu0.pc % 2 == 0)
		{
			inst = ram[cpu0.pc >> 1];
		}
		else
		{
			inst = (ram[cpu0.pc >> 1] >> 4) | (ram[(cpu0.pc >> 1) + 1] & 0xf0);
		}
		if(inst == 0xff)
		{
			break;
		}
		uint8_t opp = inst & 0x3;
		switch(opp)
		{
			case 0: {
				uint8_t reg = (inst & 0xc) >> 2;
				uint8_t val = (inst & 0xf0) >> 4;
				writeReg(val, reg, &cpu0);
				cpu0.pc += 2;
				break;
			}
			case 1:
			{
				uint8_t opt = (inst & 0xc) >> 2;
				uint8_t reg1 = (inst & 0x30) >> 4;
				uint8_t reg2 = (inst & 0xc0) >> 6;
				ao(opt, reg1, reg2, &cpu0);
				cpu0.pc += 2;
				break;
			}
			case 2:
			{
				uint8_t opt = (inst & 0xc) >> 2;
				uint8_t reg1 = (inst & 0x30) >> 4;
				uint8_t reg2 = (inst & 0xc0) >> 6;
				lo(opt, reg1, reg2, &cpu0);
				cpu0.pc += 2;
				break;
			}
			case 3:
			{
				uint8_t ext_inst = inst >> 2;
				uint16_t ptr = (ram[(cpu0.pc + 2) >> 1] | ram[(cpu0.pc + 4) >> 1]) & 0xfff;
				extension(ext_inst, &cpu0, ptr, ram);
				break;
			}
		}
		sleep(1);
	}
	return 0;
}
uint8_t readReg(uint8_t reg, cpu* cpu)
{
	switch(reg)
	{
		case 0:
		{
			return cpu->ab & 0xf;
		}
		case 1:
		{
			return cpu->ab >> 4;
		}
		case 2:
		{
			return cpu->cd & 0xf;
		}
		case 3:
		{
			return cpu->cd >> 4;
		}
	}
}
void writeReg(uint8_t val, uint8_t reg, cpu* cpu)
{
	val &= 0xf;
	switch(reg)
	{
		case 0:
		{
			cpu->ab = (cpu->ab & 0xf0) + val;
			break;
		}
		case 1:
		{
			cpu->ab = (cpu->ab & 0xf) + (val << 4);
			break;
		}
		case 2:
		{
			cpu->cd = (cpu->cd & 0xf0) + val;
			break;
		}
		case 3:
		{
			cpu->ab = (cpu->ab & 0xf) + (val << 4);
			break;
		}
	}
}
void toggleFlags(uint8_t res, cpu* cpu)
{
	cpu->flags = 0;
	if (res >= 16)
	{
		cpu->flags += 1;
	}
	if ((res & 0xf) == 0)
	{
		cpu->flags += 2;
	}
	if ((res & 0xe) != 0)
	{
		cpu->flags += 4;
	}
}
inline void ao(uint8_t opt, uint8_t reg1, uint8_t reg2, cpu* cpu)
{
	uint8_t res;
	switch(opt)
	{
		case 0:
		{
			res = readReg(reg1, cpu) + readReg(reg2, cpu);
			toggleFlags(res, cpu);
			break;
		}
		case 1:
		{
			res = readReg(reg1, cpu) - readReg(reg2, cpu);
			toggleFlags(res, cpu);
			break;
		}
		case 2:
		{
			res = readReg(reg1, cpu) + readReg(reg2, cpu) + (cpu->flags & 0x1);
			toggleFlags(res, cpu);
			break;
		}
		case 3:
		{
			res = readReg(reg1, cpu) - readReg(reg2, cpu) - (cpu->flags & 0x1);
			toggleFlags(res, cpu);
			break;
		}
	}
	writeReg(res, reg1, cpu);
}

inline void lo(uint8_t opt, uint8_t reg1, uint8_t reg2, cpu* cpu)
{
	switch(opt)
	{
		uint8_t res;
		case 0:
		{
			res = readReg(reg1, cpu) & readReg(reg2, cpu);
			toggleFlags(res, cpu);
			break;
		}
		case 1:
		{
			res = ~(readReg(reg1, cpu) | readReg(reg2, cpu));
			toggleFlags(res, cpu);
			break;
		}
		case 2:
		{
			res = readReg(reg1, cpu) ^ readReg(reg2, cpu);
			toggleFlags(res, cpu);
			break;
		}
		case 3:
		{
			if (reg2 == 1)
			{
				res = readReg(reg1, cpu);
				printf("%d\n", readReg(reg1, cpu));
			}
			else
			{
				res = readReg(reg1, cpu) >> 1;
				toggleFlags(res, cpu);
			}
			break;
		}
		writeReg(res, reg1, cpu);
	}
}
uint8_t readRam(uint16_t ptr, char* ram)
{
	uint8_t val;
	if(ptr % 2 == 0)
	{
		val = ram[ptr >> 2] & 0xf;
	}
	else
	{
		val = ram[ptr >> 2] >> 4;
	}
	return val;
}
void writeRam(uint16_t ptr, char* ram, uint8_t val)
{
	if(ptr % 2 == 0)
	{
		ram[ptr >> 1] = (ram[ptr >> 1] & 0xf0) | val;
	}
	else
	{
		ram[ptr >> 1] = (ram[ptr >> 1] & 0xf) | (val << 4);
	}
}
inline void memoryOp(uint8_t op, uint8_t reg, uint16_t ptr, cpu* cpu, char* ram)
{
	switch(op)
	{
		case 0:
		{
			writeReg(readRam(ptr, ram), reg, cpu);
			cpu->pc += 5;
			break;
		}
		case 1:
		{
			writeRam(ptr, ram, readReg(reg, cpu));
			cpu->pc += 5;
			break;
		}
		case 2:
		{
			cpu->sp = ptr;
			cpu->pc += 5;
			break;
		}
		case 3:
		{
			if(reg == 0)
			{
				cpu->pc = ptr;
			}
			else if((cpu->flags & (0x1 << (reg - 1))) == 1)
			{
				cpu->pc = ptr;
			}
			break;
		}
	}
}
inline void stackOp(uint8_t op, uint8_t reg, cpu* cpu, char* ram)
{
	switch(op)
	{
		case 0:
		{
			writeRam(cpu->sp, ram, readReg(reg, cpu));
			cpu->sp++;
			break;
		}
		case 1:
		{
			cpu->sp--;
			uint8_t val = readRam(cpu->sp, ram);
			writeReg(val, reg, cpu);
			break;
		}
		case 2:
		{
			cpu->callstack[cpu->callptr] = cpu->pc + 7;
			cpu->callptr++;
			break;
		}
		case 3:
		{
			cpu->callptr--;
			cpu->pc = cpu->callstack[cpu->callptr];
			break;
		}
	}
}
inline void extension(uint8_t inst, cpu* cpu, uint16_t ptr, char* ram)
{
	uint8_t opp = inst & 0x3;
	inst = inst >> 2;
	switch(opp)
	{
		case 0:
		{
			uint8_t reg1 = inst & 0x3;
			uint8_t reg2 = (inst & 0xc) >> 2;
			writeReg(readReg(reg1, cpu), reg2, cpu);
			cpu->pc += 2;
			break;
		}
		case 1:
		{
			uint8_t reg1 = inst & 0x3;
			uint8_t reg2 = (inst & 0xc) >> 2;
			uint8_t res = readReg(reg1, cpu) - readReg(reg2, cpu);
			toggleFlags(res, cpu);
			cpu->pc += 2;
			break;
		}
		case 2:
		{
			uint8_t op = inst & 0x3;
			uint8_t reg = (inst & 0xc) >> 2;
			printf("%d\n", ptr);
			memoryOp(op, reg, ptr, cpu, ram);
			break;
		}
		case 3:
		{
			uint8_t op = inst & 0x3;
			uint8_t reg = (inst & 0xc) >> 2;
			stackOp(op, reg, cpu, ram);
			cpu->pc += 2;
			break;
		}
	}
}
