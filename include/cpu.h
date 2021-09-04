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

        // Instruction Primitives
        // The instructions below are combined with Template{Unary, Binary, Ternary}Operation
        // By being passed as template arguments and called appropriately
        // The operations use integers to handle overflow/underflow cases correctly
        // Though they themselves could be templatized
        // (Note: the instruction primitives do not affect the CPU)

        // Add two items
        int Add(int a, int b) { return a + b; }
        int Add(int a, int b, byte carry) { return a + b + carry; }

        // Subtract two items
        int Subtract(int a, int b) { return a - b; }
        int Subtract(int a, int b, byte carry) { return a - (b + carry); }

        // Single increment
        int Increment(int a) { return ++a; }
        // Single decrement
        int Decrement(int a) { return --a; }

        // Binary AND operation
        int And(int a, int b) { return a & b; }

        // Binary OR operation
        int Or(int a, int b) { return a | b; }

        // Binary XOR operation
        int Xor(int a, int b) { return a ^ b; }

        // Binary shift left
        int ShiftLeft(int a) { return a << 1; }
        // 9 bit rotation to the left
        // NOTE: This includes the carry bit, which shows up in bit 0 if it was set
        int RotateLeft(int a, byte carry) { return ShiftLeft(a) | (carry & 0x1); }
        // 8 bit rotation to the left
        // NOTE: If the bit 7 is set, it will move into the carry bit and bit 0 as well.
        int RotateLeftWithCarry(int a) { return (a << 1) | (a >> 7); }

        // Binary shift right
        // From Z80-Heaven: The bits are all shifted right, with bit 0 put into the carry flag.
        // NOTE: in our implementation, if bit 8 is set, then the carry bit will be set
        // This means we need to make sure to mask the result back to byte
        int ShiftRight(int a) { return a >> 1 | ((a & 1) << 8); }
        // Arithmetic shift right
        // This shift preserves the value of bit 7, effectively doing a sign extension
        // Masking with 0x40 and OR'ing the result with that means we preserve bit 7 if set
        int ShiftRightArithmetic(int a) { return ShiftRight(a) | (a & 0x40); }
        // 9 bit rotation to the right
        // NOTE: This includes the carry bit and can set the carry bit
        int RotateRight(int a, byte carry) { return ShiftRight(a) | ( (carry & 0x1) << 7); }

        // Swap lower and higher nibbles
        // e.g. 0xAB -> 0xBA
        int Swap(int a) { return ((a & 0xF0) >> 4) | ((a & 0xF) << 4); }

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

        // Struct used to give context for setting CPU status flags
        // on a given operation result
        template <typename T>
        struct Context{
            const int SourceValue;
            const int DestinationValue;
            const int LongResult;
            const T   Result;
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
        template <typename TResult, byte TSize, byte TCycles,
            typename TDst, typename TSrc,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateAdd(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            auto address = cpu.Registers.PC;
            cpu.Registers.PC += TSize;

            TDst dest_handle;
            TSrc src_handle;
            auto src = dest_handle.Get(cpu);
            auto dst = src_handle.Get(cpu);

            TResult result = src + dst;
            dest_handle.Set(cpu, result);

            Context<TResult> ctx { src, dst, result, (TResult) result };

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            return TCycles;
        }

        // typedef
        typedef int (*BinaryOperator)(int, int);
        typedef int (*UnaryOperator)(int, int);

        template <typename TResult, byte TSize, byte TCycles,
            auto TExecute,
            typename TDst, typename TSrc,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateBinaryOperation(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            auto address = cpu.Registers.PC;
            cpu.Registers.PC += TSize;

            // Fetch operands
            TDst dest_handle;
            TSrc src_handle;
            int dst = dest_handle.Get(cpu);
            int src = src_handle.Get(cpu);
            const halfword mask = sizeof(TResult) == 1 ? 0xFF : 0xFFFF;

            // Execute
            int result = TExecute(src, dst);
            Context<TResult> ctx { src, dst, result, (TResult)(result & mask) };

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            // Writeback
            dest_handle.Set(cpu, (TResult)(result & mask));
            return TCycles;
        }

        template <typename TResult, byte TSize, byte TCycles,
            auto TExecute,
            typename TDst,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateUnaryOperation(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            auto address = cpu.Registers.PC;
            cpu.Registers.PC += TSize;

            // Fetch the operand
            TDst dest_handle;
            int dst = dest_handle.Get(cpu);
            const halfword mask = sizeof(TResult) == 1 ? 0xFF : 0xFFFF;

            // Execute
            int result = TExecute(dst);
            Context<TResult> ctx { 0, dst, result, (TResult)(result & mask) };

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            // Writeback
            dest_handle.Set(cpu, (TResult)(result & mask));
            return TCycles;
        }

        // Simple non-template Instruction actions

        static uint64 NoOp(CPU&);
        static uint64 SetCarry(CPU&);
        static uint64 InvertCarry(CPU&);

    };

    void NotifyInterrupt();

    uint64 Tick(uint64 cycle_time);
};

#undef MAKE_REGISTER