#include <string>
#include <string_view>

#include "typedefs.h"

#pragma once

// NOTE the macro below only works for little endian machines right now!

// General purpose CPU register
#define MAKE_REGISTER(x,y) union{ \
        struct {    \
            byte y; \
            byte x; \
        };\
        halfword x##y;\
    };\

// Function pointer to instruction action handler
// The arguments are the context (CPU, Memory and current address location)
// Returns the amount of cycles it'll take to execute
typedef uint64 (*InstructionAction)(class CPU&);

class CPU {
public: // TODO: temporary, remove to revert to private.
    // Represents the CPU Status flag bits
    enum class Flag : unsigned char {
        // Zero Flag
        Z = 1 << 7,
        // Negative bit
        N = 1 << 6,
        // Half-Carry bit
        H = 1 << 5,
        // Carry bit
        C = 1 << 4,
    };

    struct RegisterFile {
        // General purpose registers
        MAKE_REGISTER(A,F);
        MAKE_REGISTER(B,C);
        MAKE_REGISTER(D,E);
        MAKE_REGISTER(H,L);

        // Stack Pointer
        // Always points to the top of the stack
        halfword SP;

        // Program Counter
        // Always points to the next instruction
        halfword PC;

        // TODO: Save state! (and load state!)

    } Registers;

    void Set(Flag f){ Registers.F |= (byte)f; }
    void Reset(Flag f){ Registers.F &= ~(byte)f; }
    bool Check(Flag f) { return (Registers.F & (byte)f) == (byte)f; }

    class Memory* Bus;

    bool HasInterruptWaiting;

    static const std::array<InstructionAction,256> BaseTable;

    static const std::array<InstructionAction,256> CbPrefixTable;

public:
    // Primarily, namespace for holding instruction definitions and implementations
    struct Instruction {
        // deleted ctor
        Instruction() = delete;

        // Enum to represent how an instruction affects a CPU status bit
        enum class Bit : unsigned char {
            Set, Reset, Calculate, Ignore
        };

        // Struct to namespace and represent instruction operands
        struct Operand {
            Operand() = delete;

            enum class Register : halfword{
                B = 0,
                C,
                D,
                E,
                H,
                L,
                HL,
                A,
            };

            enum class OperandID : halfword{
                B = 0,
                C,
                D,
                E,
                H,
                L,
                HL,
                A,
            };

            template <typename Op, Op TVal>
            struct Accessor{
                template <Op R = TVal>
                short Get(CPU&) { return byte{0}; }

                template <Op R = TVal>
                void Set(CPU&, short) { return ; }
            };

            template <typename R>
            static short Get(CPU&) { return byte{0}; }

            template <OperandID R>
            static short Get(CPU&, halfword address) { return byte{0}; }

            template <OperandID R>
            static short Get(CPU&) { return byte{0}; }

            template <OperandID R, typename T>
            static void Set(CPU&, T val) {  }
        };

        struct Operation{
            const int SourceValue;
            const int DestinationValue;
            const int Result;
        };

        template <Flag flag>
        static bool inline IsFlagSetForResult(int result)
        { *((int*)0) = 1; return false; } // <- Specialized in implementation.

        template <Flag flag>
        static void Calculate(CPU& cpu, int result){
            if (IsFlagSetForResult<flag>(result))
                cpu.Set(CPU::Flag::N);
            else
                cpu.Reset(CPU::Flag::N);
        }

        template <Flag flag, Bit x>
        static void SetStatus(CPU& cpu, int result){
            if constexpr (x == Bit::Calculate){
                Calculate<flag>(cpu, result);
                return;
            }

            if constexpr (x != Bit::Ignore){
                if constexpr (x == Bit::Set)
                    cpu.Set(flag);
                else
                    cpu.Reset(flag);
            }
        }

        template <Bit Z, Bit N, Bit H, Bit C, typename T>
        static void EvaluateSideffects(CPU& cpu, T result){
            SetStatus<Flag::Z, Z>(cpu, result);
            SetStatus<Flag::N, N>(cpu, result);
            SetStatus<Flag::H, H>(cpu, result);
            SetStatus<Flag::C, C>(cpu, result);
        }

        // TODO: Finish example and test!
        template <Operand::OperandID Dst, Operand::OperandID Src,
                    typename ResultType, byte size, byte cycles,
                    Bit Z, Bit N, Bit H, Bit C>
        static uint64 Add(CPU& cpu) {
            auto address = cpu.Registers.PC;

            // Increase the PC to point to next instruction
            cpu.Registers.PC += size;

            ResultType src = Operand::Get<Src>(cpu);
            ResultType dst = Operand::Get<Dst>(cpu);

            ResultType result = src + dst;
            Operand::Set<Dst>(cpu, result);

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            return cycles;
        }

        template <typename TResult, byte TSize, byte TCycles,
            typename TDst, typename TSrc,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateAdd(CPU& cpu) {
            auto address = cpu.Registers.PC;

            // Increase the PC to point to next instruction
            cpu.Registers.PC += TSize;

            TDst dest_handle;
            TSrc src_handle;
            auto src = dest_handle.Get(cpu);
            auto dst = src_handle.Get(cpu);

            TResult result = src + dst;
            dest_handle.Set(cpu, result);

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            return TCycles;
        }

        static uint64 Add(CPU&);
        static uint64 NoOp(CPU&);

        template <uint64 I>
        static uint64 templateFunction();
    };

    void NotifyInterrupt();

    uint64 Tick(uint64 cycle_time);
};

#undef MAKE_REGISTER