#include <stdio.h>
#include <stdlib.h>

// http://www.obelisk.me.uk/6502
// code adapted from YouTube video : Emulating a CPU in C++ (6502) by Dev Poo

using Byte = unsigned char;
using Word = unsigned short;

using u32 = unsigned int;

struct Mem
{
    static constexpr u32 MAX_MEM = 1024 * 64;
    Byte Data[MAX_MEM];

    void Initialise()
    {
        for (u32 i = 0; i < MAX_MEM; i++)
        {
            Data[i] = 0;
        }
    }

    Byte operator[](u32 Address) const // read 1 byte
    {
        // assert here Address is < MAX_MEM
        return Data[Address];
    }

    Byte& operator[](u32 Address) { // write 1 byte into memory
        return Data[Address]; // return reference to the written part of memory
    }

    void WriteWord(u32 Cycles, Word Value, u32 Address)
    {
        Data[Address] = Value & 0xFF;
        Data[Address + 1] = (Value >> 8);
        Cycles -= 2;
    }
};

struct CPU
{
    

    Word PC; // program counter
    Word SP; // stack pointer

    Byte A, X, Y; // 8 bit registers

    // processor state register where each bit is a flag
    // status flags

    Byte C : 1;
    Byte Z : 1;
    Byte I : 1;
    Byte D : 1;
    Byte B : 1;
    Byte V : 1;
    Byte N : 1;

    void Reset(Mem& memory) // "boot-up sequence" clearing some values and reseting pointers
    {
        PC = 0xFFFC;
        SP = 0x0100;
        C = Z = I = B = V = N = D = 0;
        A = X = Y = 0;
        memory.Initialise();
    }

    Byte FetchByte(u32& Cycles, Mem& memory)
    {
        Byte Data = memory[PC];
        PC++;
        Cycles--;
        return Data;
    }

    Byte ReadByte(u32& Cycles, u32 Address, Mem& memory)
    {
        Byte Data = memory[Address];
        Cycles--;
        return Data;
    }

    Word FetchWord(u32& Cycles, Mem& memory)
    {
        Word Data = memory[PC];
        PC++;

        Data |= (memory[PC] << 8);
        PC++;
        Cycles -= 2;
        return Data;

        // if you want to handle endianness
        // you would have to swap bytes here
        // if ( PLATFORM_BIG_ENDIAN )
        // SwapBytesInWord(Data)
    }

    static constexpr Byte INS_LDA_IM = 0xA9; // immediate addressing mode
    static constexpr Byte INS_LDA_ZP = 0xA5; // zero page addressing mode
    static constexpr Byte INS_LDA_ZPX = 0xB5;
    static constexpr Byte INS_JSR = 0x20; // jump to subroutine instruction

    void LDASetStatus()
    {
        Z = (A == 0);
        N = (A & 0b10000000) > 0;
    }

    void Execute(u32 Cycles, Mem& memory)
    {
        while(Cycles > 0)
        {
            Byte Ins = FetchByte(Cycles, memory);
            switch(Ins)
            {
            case INS_LDA_IM:
            {
                Byte Value = FetchByte(Cycles, memory);
                A = Value;
                LDASetStatus();
            } break;

            case INS_LDA_ZP:
            {
                Byte ZeroPageAddress = FetchByte(Cycles, memory);
                A = ReadByte(Cycles, ZeroPageAddress, memory);
            } break;

            case INS_LDA_ZPX:
            {
                Byte ZeroPageAddress = FetchByte(Cycles, memory);
                ZeroPageAddress += X;
                Cycles--;
                A = ReadByte(Cycles, ZeroPageAddress, memory);
                LDASetStatus();
            } break;

            case INS_JSR:
            {
                // the JSR instruction pushes the address (minus one)
                // of the return point on to the stack and then sets the PC to the target memory address;
                Word SubRoutineAddress = FetchWord(Cycles, memory);
                memory.WriteWord(PC - 1, SP, Cycles);
                SP++;
                PC = SubRoutineAddress;
                Cycles--;
            } break;

            default:
            {
                printf("Instruction not handled\n");
            } break;
            }
        }
    }
};


int main()
{
    Mem mem;
    CPU cpu;
    cpu.Reset(mem);

    mem[0xFFFC] = CPU::INS_LDA_ZP;
    mem[0xFFFD] = 0x42;
    mem[0x0042] = 0x84;
    cpu.Execute(3, mem);
    return 0;
}