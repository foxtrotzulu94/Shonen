#include <array>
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

// Saves PC Address and updates it
#define UPDATE_PC(CPU, bytes) \
            auto address = CPU.Registers.PC; \
            CPU.Registers.PC += bytes;

// Creates an instance of the operand and fetches it directly
// No memory indirections are expected here.
#define UNBOX_OPERAND(CPU, TYPE, name) \
            TYPE name##_handle;  \
            auto name = name##_handle.Get(CPU);

// Creates an instance of the operand and fetches it,
// possibly incurring in a memory indirection along the way
#define UNBOX_OPERAND_WITH_ADDRESS(CPU, ADDRESS, TYPE, name) \
            TYPE name##_handle;  \
            auto name = name##_handle.Get(CPU, ADDRESS);

// Masks the result to create narrow_result and creates the instruction context as ctx
#define CREATE_INST_CONTEXT(result_name, src_name, dst_name)\
            TResult narrow_result = (TResult) result_name & mask; \
            Context ctx { result_name, (short)src_name, (short)dst_name, sizeof(TResult), narrow_result };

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

    } Registers = {0};

    void Set(Flag f){ Registers.F |= (byte)f; }
    void Reset(Flag f){ Registers.F &= ~(byte)f; }
    void Toggle(Flag f) { Registers.F ^= (byte)f; }
    bool Check(Flag f) const { return (Registers.F & (byte)f) == (byte)f; }

    // Push a value onto the stack
    void PushStack(halfword value);
    // Pop a value from the stack
    halfword PopStack();
    // Arbitrary jump to the value that is held at 'address'
    // Specifically, a 2 byte read is done at address and the resulting value
    // is assigned to the CPU's program counter
    void JumpIndirect(halfword address);
    // Do a relative jump by adding the value held at 'address' with the
    // current value of the Program Counter.
    // Specifically, 1 byte is read and treated as signed data [-128, +127]
    // That value is then added to the PC to move forwards/backwards
    void JumpRelativeToIndirect(halfword address);

    // A handle to the internal memory bus
    class Memory* Bus;

    // TODO: re-evaluate if we need these two to be separate
    // Set immediately when the HALT instruction is executed
    // The GameBoy resumes execution iff an interrupt comes in
    bool IsHalted : 1;
    // Set immediately when the STOP instruction is executed
    // The GameBoy resumes execution only when a button is pressed
    bool IsStopped: 1;

    // Indicates whether or not the GameBoy has interrupts enabled
    bool AreInterruptsEnabled : 1;
    // Used to signal that an interrupt came in and must be serviced
    // TODO: Servicing an interrupt means polling them and this variable
    //       Is only set to false once ALL pending interrupts have been serviced
    bool HasInterruptWaiting  : 1;

    static const std::array<InstructionAction,256> BaseTable;

    static const std::array<InstructionAction,256> CbPrefixTable;

public:
    // Primarily, namespace for holding instruction definitions and implementations
    struct Instruction {

        // Struct to namespace and represent instruction operands
        struct Operand {
            Operand() = delete;

            // Addressing Modes
            // We've simplified them a bit since they're fairly similar

            // Register addressing mode
            // This represents operands that are a direct access to a CPU register
            #define SINGLE_REGISTERS A, B, C, D, E, H, L
            #define DOUBLE_REGISTERS AF, BC, DE, HL, SP
            enum class Register : byte{
                // Single 8-bit register
                SINGLE_REGISTERS,
                // Wide 16-bit register
                DOUBLE_REGISTERS
            };

            // Used to represent operands that are CPU status flags
            // This is just a convenient alias for CPU::Flag
            typedef CPU::Flag StatusFlags;

            // Immediate addressing mode
            // This represents data that is found immediately besides the instruction opcode
            enum class Immediate : byte{
                // 'd' stands for Unsigned (convert to byte or halfword appropriately)
                d8, d16,
                // 'r' means data is signed and is used for relative calculations
                r8
            };

            // Indirect addressing mode
            // These operands require a memory address access prior to loading
            enum class Indirect : byte{
                // Immediate 8-bit address following the instruction
                // Must OR with 0xFF00 before dereferencing
                a8,

                // Immediate 16-bit address following the instruction
                a16,

                // Single 8-bit register dereference
                // Must OR with 0xFF00
                C,

                // Wide 16-bit registers
                BC, DE, HL,
            };

            // Template struct to access a particular operand
            // Instantiating this gives a handle to get-set a particular value
            // Default set methods will crash the program
            // Specializations are described in `operands.cpp`
            // IMPROVE: Templatize return types?
            template <typename TType, TType TVal>
            struct Accessor{
                // TODO: Delete
                template <TType R = TVal>
                short Get(const CPU&) { CRASH_NOW(); return 0; }

                // Retrieve the operand in question
                template <TType R = TVal>
                short Get(const CPU&, const halfword) { CRASH_NOW(); return 0; }

                // Set the operand
                template <TType R = TVal>
                void Set(CPU&, const halfword /*address*/, const halfword /*value*/) { return ; }
            };

            // Operand Accessor for values that are not meant to be written back to
            template <typename TType, TType TVal>
            struct ReadOnlyAccessor : public Accessor<TType, TVal> {
                // TODO: Delete
                template <TType R = TVal>
                short Get(const CPU& cpu) { return Accessor<TType, TVal>::Get<TVal>(cpu); }

                // Retrieve the operand in question
                template <TType R = TVal>
                short Get(const CPU& cpu, const halfword address) { return Accessor<TType, TVal>::Get<TVal>(cpu, address); }

                // Disable the Set method. This is a readonly operand
                template <TType R = TVal>
                void Set(CPU&, const halfword, const halfword){};
            };

            // Access constant value that are specific to the instruction
            // For example, use as ConstAccessor<7>();
            template<byte TVal>
            struct ConstAccessor{
                inline const short Get(const CPU&) { return TVal; }
                inline const short Get(const CPU&,  const halfword) { return TVal; }
            };

            // Access a CPU Status flag and compare it to a value
            // For example, 'NZ' operators would be StatusFlagAccessor<Flag::Z, false>
            template<StatusFlags TVal, bool TCompareValue = true>
            struct StatusFlagAccessor{
                bool Get(const CPU& cpu) { return cpu.Check(TVal) == TCompareValue; }
            };

            // Special Accessor for (HL+) and (HL-)
            // This really just extends what the accessor does for Indirect::HL and then executes
            // Either a post-increment or post-decrement
            // For example, '(HL-)' would be written as HLIndirectPostOpAccessor<-1>
            template<int TVal>
            struct HLIndirectPostOpAccessor : public Accessor<Indirect, Indirect::HL>{
                short Get(CPU& cpu) {
                    auto val = Accessor::Get(cpu);
                    cpu.Registers.HL += TVal;
                    return val;
                }

                short Get(CPU& cpu,  const halfword) { return Get(cpu); }

                void Set(CPU& cpu, const halfword address, const halfword value){
                    Accessor::Set(cpu, address, value);
                    cpu.Registers.HL += TVal;
                };
            };
        };

        // Struct used to give context for setting CPU status flags
        // on a given operation result
        struct Context{
            const int LongResult;
            const short SourceValue;
            const short DestinationValue;
            const short Width;
            // TODO: Verify this is the right thing to do.
            const halfword Result;
        };
        static_assert(
            sizeof(Context) == (sizeof(short) * 4) + sizeof(int),
            "`Context` struct is being padded or a new member was added");

        // deleted ctor
        Instruction() = delete;

        // CPU Status flag templates
        // These templates are used to generate and evaluate the effect
        // that an executed instruction will have on the CPU status register

        // Represents how an instruction affects a CPU status bit
        enum class Bit : unsigned char {
            Set, Reset, Calculate, Ignore
        };

        // Given context, checks if the Flag should be set or not
        template <Flag flag>
        static bool inline IsFlagSetForResult(const Context& ctx)
        { CRASH_NOW(); return false; } // <- Specialized in implementation.

        // Determine what value should be set for Flag on CPU given context.
        template <Flag flag>
        static void Calculate(CPU& cpu, const Context& context){
            if (IsFlagSetForResult<flag>(context))
                cpu.Set(flag);
            else
                cpu.Reset(flag);
        }

        // Set a particular flag according to a bit
        // Bits can be ignored (no effect), set, reset
        //  or calculated (computed according to context)
        template <Flag flag, Bit x>
        static void SetStatus(CPU& cpu, const Context& context){
            if constexpr (x == Bit::Calculate){
                Calculate<flag>(cpu, context);
                return;
            }

            if constexpr (x != Bit::Ignore){
                if constexpr (x == Bit::Set)
                    cpu.Set(flag);
                else
                    cpu.Reset(flag);
            }
        }

        // Determine the effects on CPU status flags (register F)
        // after executing an instruction given context on results.
        // A NO-OP specialization exists when the template values are Bit::Ignore.
        // Not all instructions will cause side-effects or call this function
        template <Bit Z, Bit N, Bit H, Bit C>
        static void EvaluateSideffects(CPU& cpu, const Context& context){
            SetStatus<Flag::Z, Z>(cpu, context);
            SetStatus<Flag::N, N>(cpu, context);
            SetStatus<Flag::H, H>(cpu, context);
            SetStatus<Flag::C, C>(cpu, context);
        }

        // Instruction Building Blocks
        // The instructions below are combined with Template{Unary, Binary, Ternary}Operation
        // By being passed as template arguments and called appropriately
        // The operations use integers to handle overflow/underflow cases correctly
        // Though they themselves could be templatized
        // (Note: the instruction primitives do not affect the CPU... directly at least)

        // macro for simple function calls
        #define TEMPLATE_CALL template<typename T> \
                static inline const
        #define INT_RESULT static inline const int
        #define BYTE_RESULT static inline const byte
        // macro for 2 byte const arguments
        using const_arg = const halfword;

        // Add two items
        TEMPLATE_CALL int Add(const T a, const T b) { return a + b; }
        INT_RESULT AddWithCarry(const_arg a, const_arg b, const byte carry) { return a + b + carry; }

        // Subtract two items
        INT_RESULT Subtract(const_arg a, const_arg b) { return a - b; }
        INT_RESULT SubtractWithCarry(const_arg a, const_arg b, const byte carry) { return a - (b + carry); }

        // Single increment
        INT_RESULT Increment(const_arg a) { return a + 1; }
        // Single decrement
        INT_RESULT Decrement(const_arg a) { return a - 1; }

        // Binary AND operation
        INT_RESULT And(const_arg a, const_arg b) { return a & b; }

        // Binary OR operation
        INT_RESULT Or(const_arg a, const_arg b) { return a | b; }

        // Binary XOR operation
        INT_RESULT Xor(const_arg a, const_arg b) { return a ^ b; }

        // Binary shift left.
        INT_RESULT ShiftLeft(const_arg a) { return a << 1; }
        // 9 bit rotation to the left.
        // NOTE: This includes the carry bit, which shows up in bit 0 if it was set.
        INT_RESULT RotateLeft(const_arg a, const byte carry) { return ShiftLeft(a) | (carry & 0x1); }
        // 8 bit rotation to the left.
        // NOTE: If bit 7 is set, it moves into the carry bit and bit 0 as well.
        INT_RESULT RotateLeftWithCarry(const_arg a) { return (a << 1) | (a >> 7); }

        // Binary shift right.
        // From Z80-Heaven: The bits are all shifted right, with bit 0 put into the carry flag.
        // NOTE: in our implementation, if bit 8 is set, then the carry bit will be set.
        // This means we need to make sure to mask the result back to byte.
        INT_RESULT ShiftRight(const_arg a) { return a >> 1 | ((a & 1) << 8); }
        // Arithmetic shift right.
        // This shift preserves the value of bit 7, effectively doing a sign extension.
        // Masking with 0x40 and OR'ing the result with that means we preserve bit 7 if set.
        INT_RESULT ShiftRightArithmetic(const_arg a) { return ShiftRight(a) | (a & 0x40); }
        // 9 bit rotation to the right.
        // NOTE: This includes the carry bit and can set the carry bit.
        INT_RESULT RotateRight(const_arg a, const byte carry) { return ShiftRight(a) | ( (carry & 0x1) << 7); }
        // 8 bit rotation to the right.
        // NOTE: If bit 7 is set, it moves into the carry bit and bit 0 as well.
        INT_RESULT RotateRightWithCarry(const_arg a) { return ShiftRight(a) | (( a & 1 ) << 7); }

        // Swap lower and higher nibbles
        // e.g. 0xAB -> 0xBA
        INT_RESULT Swap(const_arg a) { return ((a & 0xF0) >> 4) | ((a & 0xF) << 4); }

        // Set a particular bit of an 8-bit value
        // Corresponds to CB-prefix instruction 'SET N,VAL'
        BYTE_RESULT SetBit(const byte value, const byte bit){ return value | (1 << bit); }
        // Checks if a bit on an 8-bit value has been set
        // Corresponds to CB-prefix instruction 'BIT N,VAL'
        BYTE_RESULT CheckBit(const byte value, const byte bit){ return (value | (1 << bit)) == 1 << bit; }
        // Resets a particular bit of an 8-bit value
        // Corresponds to CB-prefix instruction 'RES N,VAL'
        BYTE_RESULT ResetBit(const byte value, const byte bit) { return value & ~(1 << bit); }

        #undef INT_RESULT
        #undef BYTE_RESULT
        #undef TEMPLATE_CALL

        // Instruction Templates.
        // These instructions are generic enough that they can be templated for all known operands
        // Below is also the definition for Template{Unary, Binary, Ternary}Operation.
        // Some macros are defined to reduce boilerplate (Updating PC, unpacking operands, etc)

        // TODO: Remove
        template <typename TResult, byte TSize, byte TCycles,
            typename TDst, typename TSrc,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateAdd(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            UPDATE_PC(cpu, TSize)

            TDst dest_handle;
            TSrc src_handle;
            auto src = dest_handle.Get(cpu);
            auto dst = src_handle.Get(cpu);

            TResult result = src + dst;
            dest_handle.Set(cpu, result);

            Context ctx { result, src, dst, sizeof(TResult), (TResult) result };

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, ctx);

            return TCycles;
        }

        // Simple Load instruction.
        // TSrc is just forwarded to TDst (i.e. 'LD TDst,TSrc').
        // All but 1 variation uses this template (see Load_HL_SPr8).
        template <typename TResult, byte TSize, byte TCycles,
            typename TDst, typename TSrc>
        static uint64 Load(CPU& cpu){
            UPDATE_PC(cpu, TSize)
            TDst dest;
            TSrc src;

            dest.Set(src.Get(cpu, address + 1));

            return TCycles;
        }

        // Generic instruction that takes 3 operands and returns a value
        // Usually these are of the form OP DST, SRC1 with SRC2 being an additional piece
        // Of these instructions, Only Add with Carry and Substract with carry fit the bill.
        template <typename TResult, byte TSize, byte TCycles,
            auto TExecute,
            typename TDst, typename TSrc1, typename TSrc2,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateTernaryOperation(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            UPDATE_PC(cpu, TSize)

            // Fetch operands
            UNBOX_OPERAND_WITH_ADDRESS(cpu, address, TDst, dest);
            UNBOX_OPERAND_WITH_ADDRESS(cpu, address, TSrc1, src1);
            UNBOX_OPERAND(cpu, TSrc2, src2);
            const halfword mask = sizeof(TResult) == 1 ? 0xFF : 0xFFFF;

            // Execute
            int result = TExecute(dest, src1, src2);
            // NOTE: we go from int to short here. Need to check for possible bugs.
            // NOTE: Additionally, src2 doesn't make the cut. This is because for ternary operations
            //       we expect TSrc2 to be some kind of bit operand (e.g. CPU carry or Z flags)
            CREATE_INST_CONTEXT(result, src1, dest)

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, ctx);

            // Writeback
            dest_handle.Set(cpu, narrow_result);
            return TCycles;
        }

        // Generic instruction that takes two operands (TDst adn TSrc), computes a value
        // and then stores the value in TDst. The actual instruction is an inline function pointer TExecute
        // Most instructions fall within this template (ADD, CMP, SUB, AND, OR, XOR)
        // Sometimes an implicit operand is defined in the mnemonic but explicitly mentioned here
        // For example, 'SUB B' can be written as 'SUB A,B' since it operates on the accumulator register 'A'
        template <typename TResult, byte TSize, byte TCycles,
            auto TExecute,
            typename TDst, typename TSrc,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateBinaryOperation(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            UPDATE_PC(cpu, TSize)

            // Fetch operands
            UNBOX_OPERAND_WITH_ADDRESS(cpu, address, TDst, dst);
            UNBOX_OPERAND_WITH_ADDRESS(cpu, address, TSrc, src);
            const halfword mask = sizeof(TResult) == 1 ? 0xFF : 0xFFFF;

            // Execute
            int result = TExecute(dst, src);
            // NOTE: we go from int to short here. Need to check for possible bugs.
            CREATE_INST_CONTEXT(result, src, dst)

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, ctx);

            // Writeback
            dst_handle.Set(cpu, address, narrow_result);
            return TCycles;
        }

        // Generic instruction where the single operand holds the value to be operated on
        // and also is where the result needs to be stored.
        // Many instructions fall under this template, like Rotate, Shift and Swap.
        template <typename TResult, byte TSize, byte TCycles,
            auto TExecute,
            typename TDst,
            Bit Z, Bit N, Bit H, Bit C>
        static uint64 TemplateUnaryOperation(CPU& cpu) {
            // Save location and increase the PC to point to next instruction
            UPDATE_PC(cpu, TSize)

            // Fetch the operand
            UNBOX_OPERAND_WITH_ADDRESS(cpu, address, TDst, dst);
            const halfword mask = sizeof(TResult) == 1 ? 0xFF : 0xFFFF;

            // Execute
            int result = TExecute(dst);
            CREATE_INST_CONTEXT(result, 0, dst)

            // Evaluate side effects
            EvaluateSideffects<Z, N, H, C>(cpu, result);

            // Writeback
            dst_handle.Set(cpu, address, narrow_result);
            return TCycles;
        }

        // Push a value onto the stack
        template <typename TOperand>
        static uint64 Push(CPU& cpu){
            UPDATE_PC(cpu, 1)

            UNBOX_OPERAND(cpu, TOperand, value)
            cpu.PushStack(value);

            return 16;
        }

        // Pop a value from the stack
        template <typename TDest>
        static uint64 Pop(CPU& cpu){
            UPDATE_PC(cpu, 1)

            TDest handle;
            handle.Set(cpu, address, cpu.PopStack());

            // Even though not explicitly handled,
            // this instruction can affect CPU status registers
            // exclusively through the use of POP AF

            return 12;
        }

        // Set the Program Counter to a given value (conditional on TCond)
        // If IsFunctionCall, this pushes the next instruction (PC + TSsize) onto the stack
        // Otherwise, this is an arbitrary Call that does not save the PC value
        // This template is used for CALL, JP and JR instructions!
        template <byte TSize, byte TCallCycles, byte TSkipCycles, typename TCond,
            bool IsFunctionCall = false, bool IsRelative = false>
        static uint64 JumpAndGo(CPU& cpu){
            static_assert((IsFunctionCall && IsRelative) == false,
                "A functional call cannot be relative on this platform!");
            UPDATE_PC(cpu, TSize)

            TCond handle;
            if (handle.Get(cpu)){
                auto location = address + 1;
                if constexpr(IsFunctionCall)
                    cpu.PushStack(cpu.Registers.PC);

                if constexpr(IsRelative)
                    cpu.JumpRelativeToIndirect(location);
                else
                    cpu.JumpIndirect(location);
                return TCallCycles;
            }

            return TSkipCycles;
        }

        // Calls into the Interrupt location
        template <byte TLocation>
        static uint64 Restart(CPU& cpu){
            UPDATE_PC(cpu, 1)
            // TODO: verify this is correct
            // PC+3 seemed like we'd skip an instruction...
            cpu.PushStack(cpu.Registers.PC);
            cpu.Registers.PC = (halfword)(TLocation & 0x00FF);
            return 16;
        }

        // Executes a return that restores the PC previous value
        template <byte TCallCycles, byte TSkipCycles, typename TCond,
            bool IsInterrupt = false>
        static uint64 Return(CPU& cpu){
            UPDATE_PC(cpu, 1)
            TCond handle;

            // RETI's (Interrupt return) are always unconditional
            // so we can short-circuit here and hint at the compiler
            if constexpr (IsInterrupt || handle.Get(cpu)){
                cpu.Registers.PC = cpu.PopStack();

                if constexpr (IsInterrupt)
                    EnableInterrupts(cpu);

                return TCallCycles;
            }

            return TSkipCycles;
        }

        // Simple non-template Instruction actions

        // NOOP
        static uint64 NoOp(CPU&);
        // Set the CPU carry flag
        static uint64 SetCarry(CPU&);
        // Invert the CPU carry flag
        static uint64 InvertCarry(CPU&);

        // Enable Interrupt handling
        static uint64 EnableInterrupts(CPU&);
        // Disable Interrupt handling
        static uint64 DisableInterrupts(CPU&);

        // Suspend CPU execution
        static uint64 Halt(CPU&);
        // Suspend System execution
        static uint64 Stop(CPU&);

        // Invert the value of the CPU A register.
        static uint64 ComplementAccumulator(CPU&);
        // BCD Adjust the CPU A register
        static uint64 DecimalAdjustAccumulator(CPU&);

        // The one load instruction that doesn't follow the pattern
        // LD HL,SP+r8 - Load Stack Pointer + signed 8 bit immediate to HL
        static uint64 Load_HL_SPr8(CPU&);
    };

    // TODO: Implement
    void NotifyInterrupt();

    // TODO: Implement
    uint64 Tick(uint64 cycle_time);
};

#undef MAKE_REGISTER
#undef UNBOX_OPERAND
#undef UNBOX_OPERAND_WITH_ADDRESS
#undef CREATE_INST_CONTEXT


using Operand = CPU::Instruction::Operand;
using Register = Operand::Register;

#define CREATE_STRUCT_HELPER(TYPE, VALUE, GET, SET) \
template<>\
struct Operand::Accessor <TYPE, TYPE::VALUE>{\
    GET(VALUE)\
    SET(VALUE)\
};

// Direct registers Accesor macros
#define REGISTER_GET(REG_NAME) \
short Get(const CPU& cpu) { return cpu.Registers.REG_NAME; }\
short Get(const CPU& cpu, const halfword) { return cpu.Registers.REG_NAME; }

#define REGISTER_SET_BYTE(REG_NAME) void  Set(CPU& cpu, const halfword, const halfword val) { cpu.Registers.REG_NAME =  (val & 0xFF); }
#define REGISTER_SET_HALFWORD(REG_NAME) void  Set(CPU& cpu, const halfword, const halfword val) { cpu.Registers.REG_NAME =  val; }
#define REGISTER_SET(REG_NAME, TYPE) REGISTER_SET_##TYPE

#define CREATE_REGISTER_STRUCT(REG_NAME, TYPE) CREATE_STRUCT_HELPER(Register, REG_NAME, REGISTER_GET, REGISTER_SET_##TYPE)
#define CREATE_BYTE_REGISTER_STRUCT(REG_NAME) CREATE_REGISTER_STRUCT(REG_NAME, BYTE)

CREATE_BYTE_REGISTER_STRUCT(A)