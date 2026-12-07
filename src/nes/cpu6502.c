#include "cpu6502.h"
#include "emulator.h"
#include "utils.h"


static uint8_t read(c6502* ctx, uint16_t address);
static void write(c6502* ctx, uint16_t address, uint8_t value);
static void tick_dma(c6502* ctx, DMA* dma, uint16_t bus_addr);
static uint16_t get_address(c6502* ctx);
static uint16_t read_abs_address(c6502 *ctx, uint16_t offset);
static uint16_t read_abs_address_(c6502 *ctx, uint16_t offset);
static void set_ZN(c6502* ctx, uint8_t value);
static void fast_set_ZN(c6502* ctx, uint8_t value);
static uint8_t shift_l(c6502* ctx, uint8_t val);
static uint8_t shift_r(c6502* ctx, uint8_t val);
static uint8_t rot_l(c6502* ctx, uint8_t val);
static uint8_t rot_r(c6502* ctx, uint8_t val);
static void push(c6502* ctx, uint8_t value);
static void push_address(c6502* ctx, uint16_t address);
static void push_address_(c6502* ctx, uint16_t address);
static uint8_t pop(c6502* ctx);
static uint8_t pop_(c6502* ctx);
static uint16_t pop_address(c6502* ctx);
static uint16_t pop_address_(c6502* ctx);
static uint8_t has_page_break(uint16_t addr1, uint16_t addr2);
static void interrupt_(c6502* ctx);
static void poll_interrupt(c6502* ctx);
static void rti(c6502* ctx);
static void rti_(c6502* ctx);

void init_cpu(struct Emulator* emulator){
    struct c6502* cpu = &emulator->cpu;
    cpu->emulator = emulator;
    cpu->interrupt = NOI;
    cpu->polled_interrupt = NOI;
    set_cpu_mode(cpu, CPU_EXEC);
    cpu->memory = &emulator->mem;
    cpu->ppu = &emulator->ppu;
    cpu->apu = &emulator->apu;
    cpu->sr_started = 0;
    cpu->NMI_hook = NULL;

    cpu->oam.type = DMA_OAM;
    cpu->dmc.type = DMA_DMC;

    cpu->ac = cpu->x = cpu->y = cpu->state = 0;
    cpu->t_cycles = 0;
    cpu->sr = 0x24;
    cpu->sp = 0xfd;
    cpu->pc = read_abs_address_(cpu, RESET_ADDRESS);
}

void reset_cpu(c6502* cpu){
    cpu->sr |= INTERRUPT;
    set_cpu_mode(cpu, CPU_EXEC);
    cpu->sp -= 3;
    cpu->pc = read_abs_address_(cpu, RESET_ADDRESS);
    cpu->t_cycles = 0;
    cpu->sr_started = 0;
    cpu->NMI_hook = NULL;
    cpu->dmc.phase = DMA_CLEAR;
    cpu->dmc.phase = DMA_CLEAR;
    cpu->dmc.abort = 0;
}

void schedule_dma(c6502* ctx, DMA_Type type, uint16_t src, uint8_t* dst, uint16_t len, uint16_t offset) {
    DMA* dma = type == DMA_DMC? &ctx->dmc : &ctx->oam;
    if (!(dma->phase == DMA_CLEAR)) {
        if (dma->type == DMA_OAM)
            dma->src_address = src;
        return;
    }
    dma->src_address = src;
    dma->length = len;
    dma->offset = offset > len ? len : offset;
    dma->dst = dst;
    dma->index = 0;
    dma->abort = 0;
    dma->phase = DMA_HALTING;
}

static void tick_dma(c6502* ctx, DMA* dma, uint16_t bus_addr) {
    switch (dma->phase) {
        case DMA_ALIGNING:
            dma->phase = DMA_READ;
            break;
        case DMA_HALTING:
            if (dma->abort) {
                dma->abort = 0;
                dma->phase = DMA_CLEAR;
                break;
            }
            if (dma->type == DMA_DMC)
                dma->phase = DMA_DUMMY;
            else if (ctx->apu->cycles & 1)
                dma->phase = DMA_ALIGNING;
            else
                dma->phase = DMA_READ;
            break;
        case DMA_DUMMY:
            if (ctx->apu->cycles & 1)
                dma->phase = DMA_ALIGNING;
            else
                dma->phase = DMA_READ;
            break;
        case DMA_READ: {
            uint16_t effective_addr = dma->src_address + dma->index;
            uint8_t apu_activated = bus_addr >= 0x4000 && bus_addr <= 0x401f;

            if (apu_activated) {
                uint16_t internal_addr = 0x4000 | (effective_addr & 0x1f);

                switch (internal_addr) {
                    case 0x4015:
                        dma->buffer = read_mem(ctx->memory, internal_addr);
                        if (effective_addr != internal_addr) {
                            dma->buffer = (dma->buffer & ~BIT_5) | (ctx->memory->bus & BIT_5);
                            ctx->memory->bus = dma->buffer;
                            read_mem(ctx->memory, effective_addr);
                        }
                        break;
                    case 0x4016:
                    case 0x4017:
                        dma->buffer = read_mem(ctx->memory, internal_addr);
                        if (effective_addr != internal_addr) {
                            uint8_t extern_val = read_mem(ctx->memory, effective_addr);
                            ctx->memory->bus = dma->buffer & 0x1f | extern_val & 0xe0;
                            dma->buffer = extern_val & 0xe0 | ((dma->buffer & 0x1f) & (extern_val & 0x1f));
                        }
                        break;
                    default:
                        dma->buffer = read_mem(ctx->memory, effective_addr);
                        break;
                }
            } else {
                if (effective_addr >= 0x4000 && effective_addr <= 0x401f)
                    dma->buffer = ctx->memory->bus;
                else
                    dma->buffer = read_mem(ctx->memory, effective_addr);
            }

            if (dma->type == DMA_OAM)
                dma->phase = DMA_WRITE;
            else {
                dma->dst[dma->index++] = dma->buffer;
                dma->phase = DMA_CLEAR;
                dmc_complete(ctx->apu);
            }
            break;
        }
        case DMA_WRITE: {
            uint16_t effective_index = dma->offset + dma->index;
            if (effective_index >= dma->length)
                effective_index -= dma->length;

            dma->dst[effective_index] = dma->buffer;

            if (++dma->index >= dma->length) {
                dma->phase = DMA_CLEAR;
            } else
                dma->phase = DMA_READ;
            break;
        }
        case DMA_CLEAR:
        default:
            break;
    }
}

static uint8_t read(c6502* ctx, uint16_t address) {
    uint8_t was_active = 0;
    while (ctx->dmc.phase > DMA_CLEAR || ctx->oam.phase > DMA_CLEAR) {
        if (ctx->dmc.phase < DMA_READ && ctx->oam.phase < DMA_READ) {
            ctx->ibus = read_mem(ctx->memory, address);
        }
        if (ctx->dmc.phase == DMA_READ && ctx->oam.phase == DMA_READ) {
            ctx->oam.phase = DMA_ALIGNING;
            tick_dma(ctx, &ctx->dmc, address);
        } else {
            tick_dma(ctx, &ctx->dmc, address);
            tick_dma(ctx, &ctx->oam, address);
        }
        tick_master_clock(ctx->emulator);
        was_active = 1;
    }
    if (was_active) ctx->state |= DMA_OCCURRED;

    ctx->ibus = read_mem(ctx->memory, address);
    tick_master_clock(ctx->emulator);
    return ctx->ibus;
}
static void write(c6502* ctx, uint16_t address, uint8_t value) {
    if (ctx->dmc.abort) {
        ctx->dmc.abort = 0;
        ctx->dmc.phase = DMA_CLEAR;
    }
    ctx->ibus = value;
    write_mem(ctx->memory, address, value);
    tick_master_clock(ctx->emulator);
}

uint8_t run_cpu_subroutine(c6502* ctx, uint16_t address) {
    if (ctx->mode & CPU_SR_ANY) {
        LOG(TRACE, "Unable to start subroutine $%4x, pending subroutine %x",address, ctx->sub_address);
        return CPU_SR;
    }
    ctx->sub_address = address;
    set_cpu_mode(ctx, ctx->mode | CPU_SR);
    LOG(TRACE, "Running subroutine: $%4x",ctx->sub_address);
    return 0;
}

void set_cpu_mode(c6502* ctx, CPUMode mode) {
    ctx->mode = mode;
    LOG(TRACE, "CPU mode: %d",mode);
}

static void interrupt_(c6502* ctx){
    uint16_t addr;
    uint8_t set_brk = 0;
    uint8_t interrupt = ctx->polled_interrupt;
    ctx->polled_interrupt = 0;
    push_address(ctx, ctx->pc);

    if(interrupt & BRK_I) {
        ctx->interrupt &= ~BRK_I;
        set_brk = 1;
        addr = IRQ_ADDRESS;
        if (ctx->interrupt & NMI) {
            addr = NMI_ADDRESS;
            ctx->interrupt &= ~NMI;
        }
    }
    else if(interrupt & NMI) {
        addr = NMI_ADDRESS;
        ctx->interrupt &= ~NMI;
    }
    else if(interrupt & IRQ) {
        addr = IRQ_ADDRESS;
        if (ctx->interrupt & NMI) {
            addr = NMI_ADDRESS;
            ctx->interrupt &= ~NMI;
        }
    } else {
        LOG(ERROR, "No interrupt set");
        return;
    }

    push(ctx, ctx->sr & ~BIT_4 | BIT_5 | (set_brk ? BIT_4 : 0));
    ctx->sr |= INTERRUPT;
    ctx->pc = read_abs_address(ctx, addr);
    if (addr == NMI_ADDRESS && ctx->NMI_hook != NULL) {
        push_address_(ctx, ctx->sub_address);
        ctx->NMI_hook(ctx, 0);
        ctx->sr_started = 0;
        LOG(TRACE, "NMI wrapper at $%4x", ctx->sub_address);
        set_cpu_mode(ctx, ctx->mode | CPU_NMI_SR);
    }
}

static void rti(c6502* ctx) {
    read(ctx, STACK_START + ctx->sp);
    ctx->sr &= (BIT_4 | BIT_5);
    ctx->sr |= pop(ctx) & ~(BIT_4 | BIT_5);
    ctx->pc = pop_address(ctx);
    if (ctx->mode & CPU_ISR) {
        LOG(TRACE, "ISR completed");
        set_cpu_mode(ctx, ctx->mode & ~CPU_ISR);
    }
}

static void rti_(c6502* ctx) {
    ctx->sr &= (BIT_4 | BIT_5);
    ctx->sr |= pop_(ctx) & ~(BIT_4 | BIT_5);
    ctx->pc = pop_address_(ctx);
    if (ctx->mode & CPU_ISR) {
        LOG(TRACE, "ISR completed");
        set_cpu_mode(ctx, ctx->mode & ~CPU_ISR);
    }
}

void interrupt(c6502* ctx, const Interrupt code) {
    if(code == NMI) {
        if(!ctx->NMI_line) {
            ctx->interrupt |= NMI;
        }
        ctx->NMI_line = 1;
    }else {
        ctx->interrupt |= code;
    }
}

void interrupt_clear(c6502* ctx, const Interrupt code) {
    if(code == NMI) ctx->NMI_line = 0;
    else ctx->interrupt &= ~code;
}

static uint8_t is_branch_taken(c6502* ctx){
    switch(ctx->instruction->opcode){
        case BCC:
            return (ctx->sr & CARRY) == 0;
        case BCS:
            return (ctx->sr & CARRY) > 0;
        case BEQ:
            return (ctx->sr & ZERO) > 0;
        case BNE:
            return (ctx->sr & ZERO) == 0;
        case BMI:
            return (ctx->sr & NEGATIVE) > 0;
        case BPL:
            return (ctx->sr & NEGATIVE) == 0;
        case BVC:
            return (ctx->sr & OVERFLW) == 0;
        case BVS:
            return (ctx->sr & OVERFLW) > 0;
        default:
            return 0;
    }
}

static void poll_interrupt(c6502* ctx) {
    if(ctx->interrupt & ~IRQ || (ctx->interrupt & IRQ && !(ctx->sr & INTERRUPT))){
        ctx->polled_interrupt = ctx->interrupt;
    } else {
        ctx->polled_interrupt = 0;
    }
}


void execute(c6502* ctx){

    if (!ctx->mode) {
        read(ctx, 0x0000);
        return;
    }
    if ((ctx->mode & CPU_NMI_SR || (ctx->mode & (CPU_SR | CPU_ISR)) == CPU_SR) && ctx->sr_started == 0) {
        push_address_(ctx, ctx->pc);
        push_address_(ctx, SENTINEL_ADDR);
        ctx->pc = ctx->sub_address;
        ctx->sr_started = 1;
    }

    if(ctx->polled_interrupt) {
        LOG(TRACE, "Starting ISR: $%2x", ctx->polled_interrupt);
        read(ctx, ctx->pc);
        read(ctx, ctx->pc + 1);
        interrupt_(ctx);
        set_cpu_mode(ctx, ctx->mode | CPU_ISR);
        return;
    }
    if (!(ctx->mode & CPU_EXEC_ANY)) {
        poll_interrupt(ctx);
        read(ctx, 0x0000);
        return;
    }
    ctx->state &= ~DMA_OCCURRED;
    uint8_t opcode = read(ctx, ctx->pc++);
    ctx->instruction = &instructionLookup[opcode];
    ctx->address = get_address(ctx);

    uint16_t address = ctx->address;

    switch (ctx->instruction->opcode) {

        case LDA:
            poll_interrupt(ctx);
            ctx->ac = read(ctx, address);
            set_ZN(ctx, ctx->ac);
            break;
        case LDX:
            poll_interrupt(ctx);
            ctx->x = read(ctx, address);
            set_ZN(ctx, ctx->x);
            break;
        case LDY:
            poll_interrupt(ctx);
            ctx->y = read(ctx, address);
            set_ZN(ctx, ctx->y);
            break;
        case STA:
            poll_interrupt(ctx);
            write(ctx, address, ctx->ac);
            break;
        case STY:
            poll_interrupt(ctx);
            write(ctx, address, ctx->y);
            break;
        case STX:
            poll_interrupt(ctx);
            write(ctx, address, ctx->x);
            break;

        case TAX:
            ctx->x = ctx->ac;
            set_ZN(ctx, ctx->x);
            break;
        case TAY:
            ctx->y = ctx->ac;
            set_ZN(ctx, ctx->y);
            break;
        case TXA:
            ctx->ac = ctx->x;
            set_ZN(ctx, ctx->ac);
            break;
        case TYA:
            ctx->ac = ctx->y;
            set_ZN(ctx, ctx->ac);
            break;

        case TSX:
            ctx->x = ctx->sp;
            set_ZN(ctx, ctx->x);
            break;
        case TXS:
            ctx->sp = ctx->x;
            break;
        case PHA:
            read(ctx, ctx->pc);
            poll_interrupt(ctx);
            push(ctx, ctx->ac);
            break;
        case PHP:
            read(ctx, ctx->pc);
            poll_interrupt(ctx);
            push(ctx, ctx->sr | BIT_4 | BIT_5);
            break;
        case PLA:
            read(ctx, ctx->pc);
            read(ctx, STACK_START + ctx->sp);
            poll_interrupt(ctx);
            ctx->ac = pop(ctx);
            set_ZN(ctx, ctx->ac);
            break;
        case PLP:
            read(ctx, ctx->pc);
            read(ctx, STACK_START + ctx->sp);
            poll_interrupt(ctx);
            ctx->sr = pop(ctx);
            break;

        case AND:
            poll_interrupt(ctx);
            ctx->ac &= read(ctx, address);
            set_ZN(ctx, ctx->ac);
            break;
        case EOR:
            poll_interrupt(ctx);
            ctx->ac ^= read(ctx, address);
            set_ZN(ctx, ctx->ac);
            break;
        case ORA:
            poll_interrupt(ctx);
            ctx->ac |= read(ctx, address);
            set_ZN(ctx, ctx->ac);
            break;
        case BIT: {
            poll_interrupt(ctx);
            uint8_t opr = read(ctx, address);
            ctx->sr &= ~(NEGATIVE | OVERFLW | ZERO);
            ctx->sr |= (!(opr & ctx->ac) ? ZERO: 0);
            ctx->sr |= (opr & (NEGATIVE | OVERFLW));
            break;
        }

        case ADC: {
            poll_interrupt(ctx);
            uint8_t opr = read(ctx, address);
            uint16_t sum = ctx->ac + opr + ((ctx->sr & CARRY) != 0);
            ctx->sr &= ~(CARRY | OVERFLW | NEGATIVE | ZERO);
            ctx->sr |= (sum & 0xFF00 ? CARRY: 0);
            ctx->sr |= ((ctx->ac ^ sum) & (opr ^ sum) & 0x80) ? OVERFLW: 0;
            ctx->ac = sum;
            fast_set_ZN(ctx, ctx->ac);
            break;
        }
        case SBC: {
            poll_interrupt(ctx);
            uint8_t opr = read(ctx, address);
            uint16_t diff = ctx->ac - opr - ((ctx->sr & CARRY) == 0);
            ctx->sr &= ~(CARRY | OVERFLW | NEGATIVE | ZERO);
            ctx->sr |= (!(diff & 0xFF00)) ? CARRY : 0;
            ctx->sr |= ((ctx->ac ^ diff) & (~opr ^ diff) & 0x80) ? OVERFLW: 0;
            ctx->ac = diff;
            fast_set_ZN(ctx, ctx->ac);
            break;
        }
        case CMP: {
            poll_interrupt(ctx);
            uint8_t opr = read(ctx, address);
            uint16_t diff = ctx->ac - opr;
            ctx->sr &= ~(CARRY | NEGATIVE | ZERO);
            ctx->sr |= !(diff & 0xFF00) ? CARRY: 0;
            fast_set_ZN(ctx, diff);
            break;
        }
        case CPX: {
            poll_interrupt(ctx);
            uint16_t diff = ctx->x - read(ctx, address);
            ctx->sr &= ~(CARRY | NEGATIVE | ZERO);
            ctx->sr |= !(diff & 0x100) ? CARRY: 0;
            fast_set_ZN(ctx, diff);
            break;
        }
        case CPY: {
            poll_interrupt(ctx);
            uint16_t diff = ctx->y - read(ctx, address);
            ctx->sr &= ~(CARRY | NEGATIVE | ZERO);
            ctx->sr |= !(diff & 0xFF00) ? CARRY: 0;
            fast_set_ZN(ctx, diff);
            break;
        }

        case DEC:{
            uint8_t m = read(ctx, address);
            write(ctx, address, m--);
            poll_interrupt(ctx);
            write(ctx, address, m);
            set_ZN(ctx, m);
            break;
        }
        case DEX:
            ctx->x--;
            set_ZN(ctx, ctx->x);
            break;
        case DEY:
            ctx->y--;
            set_ZN(ctx, ctx->y);
            break;
        case INC:{
            uint8_t m = read(ctx, address);
            write(ctx, address, m++);
            poll_interrupt(ctx);
            write(ctx, address, m);
            set_ZN(ctx, m);
            break;
        }
        case INX:
            ctx->x++;
            set_ZN(ctx, ctx->x);
            break;
        case INY:
            ctx->y++;
            set_ZN(ctx, ctx->y);
            break;

        case ASL:
            if(ctx->instruction->mode == ACC) {
                ctx->ac = shift_l(ctx, ctx->ac);
            }else{
                uint8_t m = read(ctx, address);
                write(ctx, address, m);
                poll_interrupt(ctx);
                write(ctx, address, shift_l(ctx, m));
            }
            break;
        case LSR:
            if(ctx->instruction->mode == ACC) {
                ctx->ac = shift_r(ctx, ctx->ac);
            }else{
                uint8_t m = read(ctx, address);
                write(ctx, address, m);
                poll_interrupt(ctx);
                write(ctx, address, shift_r(ctx, m));
            }
            break;
        case ROL:
            if(ctx->instruction->mode == ACC){
                ctx->ac = rot_l(ctx, ctx->ac);
            }else{
                uint8_t m = read(ctx, address);
                write(ctx, address, m);
                poll_interrupt(ctx);
                write(ctx, address, rot_l(ctx, m));
            }
            break;
        case ROR:
            if(ctx->instruction->mode == ACC){
                ctx->ac = rot_r(ctx, ctx->ac);
            }else{
                uint8_t m = read(ctx, address);
                write(ctx, address, m);
                poll_interrupt(ctx);
                write(ctx, address, rot_r(ctx, m));
            }
            break;

        case JMP:
            ctx->pc = address;
            break;
        case JSR: {
            uint8_t lo = read(ctx, ctx->pc++);
            read(ctx, STACK_START + ctx->sp);
            push_address(ctx, ctx->pc);
            poll_interrupt(ctx);
            ctx->pc = lo | read(ctx, ctx->pc) << 8;
            break;
        }
        case RTS:
            read(ctx, ctx->pc);
            read(ctx, STACK_START + ctx->sp);
            ctx->pc = pop_address(ctx);
            poll_interrupt(ctx);
            read(ctx, ctx->pc++);
            if ((ctx->mode & CPU_SR_ANY) && ctx->pc == SENTINEL_ADDR + 1) {
                ctx->pc = pop_address_(ctx);
                ctx->memory->bus = ctx->pc >> 8;
                if (ctx->mode & CPU_NMI_SR) {
                    if (ctx->NMI_hook != NULL) ctx->NMI_hook(ctx, 1);
                    LOG(TRACE, "NMI wrapper at $%4x ended", ctx->sub_address);
                    ctx->sub_address = pop_address_(ctx);
                    set_cpu_mode(ctx, ctx->mode & ~CPU_NMI_SR);
                    if (!(ctx->mode & CPU_SR)) ctx->sr_started = 0;
                    rti_(ctx);
                }else {
                    LOG(TRACE, "Exiting subroutine $%4x", ctx->sub_address);
                    set_cpu_mode(ctx, ctx->mode & ~CPU_SR);
                    ctx->sr_started = 0;
                }
            }
            break;

        case BCC:case BCS:case BEQ:case BMI:case BNE:case BPL:case BVC:case BVS: {
            poll_interrupt(ctx);
            int8_t offset = (int8_t)read(ctx, ctx->pc++);
            if(is_branch_taken(ctx)) {
                read(ctx, ctx->pc);
                if (has_page_break(ctx->pc + offset, ctx->pc)) {
                    uint8_t first_poll = ctx->polled_interrupt;
                    poll_interrupt(ctx);
                    ctx->polled_interrupt |= first_poll;
                    read(ctx, ctx->pc & 0xff00 | (ctx->pc & 0xff) + offset & 0xff);
                }
                ctx->pc += offset;
            }
            break;
        }

        case CLC:
            ctx->sr &= ~CARRY;
            break;
        case CLD:
            ctx->sr &= ~DECIMAL_;
            break;
        case CLI:
            ctx->sr &= ~INTERRUPT;
            break;
        case CLV:
            ctx->sr &= ~OVERFLW;
            break;
        case SEC:
            ctx->sr |= CARRY;
            break;
        case SED:
            ctx->sr |= DECIMAL_;
            break;
        case SEI:
            ctx->sr |= INTERRUPT;
            break;

        case BRK:
            read(ctx, ctx->pc++);
            ctx->polled_interrupt |= BRK_I;
            interrupt_(ctx);
            break;
        case RTI:
            read(ctx, ctx->pc);
            rti(ctx);
            poll_interrupt(ctx);
            break;
        case NOP:
            if (ctx->instruction->mode != ACC && ctx->instruction->mode != NONE && ctx->instruction->mode != IMPL) {
                poll_interrupt(ctx);
                read(ctx, address);
            }
            break;

        case ALR:
            poll_interrupt(ctx);
            ctx->ac &= read(ctx, address);
            ctx->ac = shift_r(ctx, ctx->ac);
            break;
        case ANC:
            poll_interrupt(ctx);
            ctx->ac = ctx->ac & read(ctx, address);
            ctx->sr &= ~(CARRY | ZERO | NEGATIVE);
            ctx->sr |= (ctx->ac & NEGATIVE) ? (CARRY | NEGATIVE): 0;
            ctx->sr |= ((!ctx->ac)? ZERO: 0);
            break;
        case ANE:
            poll_interrupt(ctx);
            ctx->ac = ctx->x & read(ctx, address);
            set_ZN(ctx, ctx->ac);
            break;
        case ARR: {
            poll_interrupt(ctx);
            uint8_t val = ctx->ac & read(ctx, address);
            uint8_t rotated = val >> 1;
            rotated |= (ctx->sr & CARRY) << 7;
            ctx->sr &= ~(CARRY | ZERO | NEGATIVE | OVERFLW);
            ctx->sr |= (rotated & BIT_6) ? CARRY: 0;
            ctx->sr |= (((rotated & BIT_6) >> 1) ^ (rotated & BIT_5)) ? OVERFLW: 0;
            fast_set_ZN(ctx, rotated);
            ctx->ac = rotated;
            break;
        }
        case AXS: {
            poll_interrupt(ctx);
            uint8_t opr = read(ctx, address);
            ctx->x = ctx->x & ctx->ac;
            uint16_t diff = ctx->x - opr;
            ctx->sr &= ~(CARRY | NEGATIVE | ZERO);
            ctx->sr |= (!(diff & 0xFF00)) ? CARRY : 0;
            ctx->x = diff;
            fast_set_ZN(ctx, ctx->x);
            break;
        }
        case LAX:
            poll_interrupt(ctx);
            ctx->ac = read(ctx, address);
            ctx->x = ctx->ac;
            set_ZN(ctx, ctx->ac);
            break;
        case SAX: {
            poll_interrupt(ctx);
            write(ctx, address, ctx->ac & ctx->x);
            break;
        }
        case DCP: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m--);
            write(ctx, address, m);
            poll_interrupt(ctx);
            uint16_t diff = ctx->ac - m;
            ctx->sr &= ~(CARRY | NEGATIVE | ZERO);
            ctx->sr |= !(diff & 0xFF00) ? CARRY: 0;
            fast_set_ZN(ctx, diff);
            break;
        }
        case ISB: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m++);
            poll_interrupt(ctx);
            write(ctx, address, m);
            uint16_t diff = ctx->ac - m - ((ctx->sr & CARRY) == 0);
            ctx->sr &= ~(CARRY | OVERFLW | NEGATIVE | ZERO);
            ctx->sr |= (!(diff & 0xFF00)) ? CARRY : 0;
            ctx->sr |= ((ctx->ac ^ diff) & (~m ^ diff) & 0x80) ? OVERFLW: 0;
            ctx->ac = diff;
            fast_set_ZN(ctx, ctx->ac);
            break;
        }
        case RLA: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m);
            poll_interrupt(ctx);
            m = rot_l(ctx, m);
            write(ctx, address, m);
            ctx->ac &= m;
            set_ZN(ctx, ctx->ac);
            break;
        }
        case RRA: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m);
            poll_interrupt(ctx);
            m = rot_r(ctx, m);
            write(ctx, address, m);
            uint16_t sum = ctx->ac + m + ((ctx->sr & CARRY) != 0);
            ctx->sr &= ~(CARRY | OVERFLW | NEGATIVE | ZERO);
            ctx->sr |= (sum & 0xFF00 ? CARRY : 0);
            ctx->sr |= ((ctx->ac ^ sum) & (m ^ sum) & 0x80) ? OVERFLW : 0;
            ctx->ac = sum;
            fast_set_ZN(ctx, sum);
            break;
        }
        case SLO: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m);
            poll_interrupt(ctx);
            m = shift_l(ctx, m);
            write(ctx, address, m);
            ctx->ac |= m;
            set_ZN(ctx, ctx->ac);
            break;
        }
        case SRE: {
            uint8_t m = read(ctx, address);
            write(ctx, address, m);
            poll_interrupt(ctx);
            m = shift_r(ctx, m);
            write(ctx, address, m);
            ctx->ac ^= m;
            set_ZN(ctx, ctx->ac);
            break;
        }

        case SHY: {
            const uint8_t val = ctx->state & DMA_OCCURRED ? ctx->y: ctx->y & ((ctx->raw_address >> 8) + 1);
            if (has_page_break(ctx->raw_address, address))
                address = (address & 0xff) | (val << 8);
            poll_interrupt(ctx);
            write(ctx, address, val);
            break;
        }
        case SHX: {
            const uint8_t val = ctx->state & DMA_OCCURRED ? ctx->x: ctx->x & ((ctx->raw_address >> 8) + 1);
            if (has_page_break(ctx->raw_address, address))
                address = (address & 0xff) | (val << 8);
            poll_interrupt(ctx);
            write(ctx, address, val);
            break;
        }
        case SHA: {
            const uint8_t val = ctx->state & DMA_OCCURRED ? ctx->x & ctx->ac: ctx->x & ctx->ac & ((ctx->raw_address >> 8) + 1);
            if (has_page_break(ctx->raw_address, address))
                address = (address & 0xff) | (val << 8);
            poll_interrupt(ctx);
            write(ctx, address, val);
            break;
        }
        case SHS:
            ctx->sp = ctx->ac & ctx->x;
            const uint8_t val = ctx->state & DMA_OCCURRED ? ctx->x & ctx->ac: ctx->x & ctx->ac & ((ctx->raw_address >> 8) + 1);
            if (has_page_break(ctx->raw_address, address))
                address = (address & 0xff) | (val << 8);
            poll_interrupt(ctx);
            write(ctx, address, val);
            break;
        case LAS:
            poll_interrupt(ctx);
            ctx->ac = ctx->x = ctx->sp = read(ctx, address) & ctx->sp;
            set_ZN(ctx, ctx->ac);
            break;
        default:
            break;
    }
}

static uint16_t read_abs_address(c6502 *ctx, uint16_t offset){
    uint8_t lo = read(ctx, offset);
    uint8_t hi = read(ctx, offset + 1);
    return (hi << 8) | lo;
}

static uint16_t read_abs_address_(c6502 *ctx, uint16_t offset){
    uint8_t lo = read_mem(ctx->memory, offset);
    uint8_t hi = read_mem(ctx->memory, offset + 1);
    return (hi << 8) | lo;
}

static uint16_t get_address(c6502* ctx){
    uint16_t addr, hi,lo;
    switch (ctx->instruction->mode) {
        case IMPL:
        case ACC:
        case NONE:
            poll_interrupt(ctx);
            read(ctx, ctx->pc);
            ctx->raw_address = 0;
            return 0;
        case REL: {
            return 0;
        }
        case IMT:
            ctx->raw_address = ctx->pc + 1;
            return ctx->pc++;
        case ZPG:
            ctx->raw_address = ctx->pc + 1;
            return read(ctx, ctx->pc++);
        case ZPG_X:
            addr = ctx->raw_address = read(ctx, ctx->pc++);
            read(ctx, addr);
            return (addr + ctx->x) & 0xFF;
        case ZPG_Y:
            addr = ctx->raw_address = read(ctx, ctx->pc++);
            read(ctx, addr);
            return (addr + ctx->y) & 0xFF;
        case ABS:
            lo = read(ctx, ctx->pc++);
            if (ctx->instruction->opcode == JMP)
                poll_interrupt(ctx);
            addr = ctx->raw_address = lo | read(ctx, ctx->pc++) << 8;
            return addr;
        case ABS_X:
            addr = ctx->raw_address = read_abs_address(ctx, ctx->pc);
            ctx->pc += 2;
            switch (ctx->instruction->opcode) {
                case STA:case ASL:case DEC:case INC:case LSR:case ROL:case ROR:
                case SLO:case RLA:case SRE:case RRA:case DCP:case ISB: case SHY:
                    read(ctx, (addr & 0xff00) | ((addr + ctx->x) & 0xff));
                    break;
                default:
                    if(has_page_break(addr, addr + ctx->x)) {
                        read(ctx, (addr & 0xff00) | ((addr + ctx->x) & 0xff));
                    }
            }
            return addr + ctx->x;
        case ABS_Y:
            addr = ctx->raw_address = read_abs_address(ctx, ctx->pc);
            ctx->pc += 2;
            switch (ctx->instruction->opcode) {
                case STA:case SLO:case RLA:case SRE:case RRA:case DCP:case ISB: case NOP:
                case SHX:case SHA:case SHS:
                    read(ctx, (addr & 0xff00) | ((addr + ctx->y) & 0xff));
                    break;
                default:
                    if(has_page_break(addr, addr + ctx->y)) {
                        read(ctx, (addr & 0xff00) | ((addr + ctx->y) & 0xff));
                    }
            }
            return addr + ctx->y;
        case IND:
            addr = ctx->raw_address = read_abs_address(ctx, ctx->pc);
            ctx->pc += 2;
            lo = read(ctx, addr);
            poll_interrupt(ctx);
            hi = read(ctx, (addr & 0xFF00) | (addr + 1) & 0xFF);
            return (hi << 8) | lo;
        case IDX_IND:
            addr = read(ctx, ctx->pc++);
            read(ctx, addr);
            addr = (addr + ctx->x) & 0xff;
            lo = read(ctx, addr);
            hi = read(ctx, (addr + 1) & 0xFF);
            addr = ctx->raw_address = (hi << 8) | lo;
            return addr;
        case IND_IDX:
            addr = read(ctx, ctx->pc++);
            lo = read(ctx, addr & 0xFF);
            hi = read(ctx, (addr + 1) & 0xFF);
            addr = ctx->raw_address = (hi << 8) | lo;
            switch (ctx->instruction->opcode) {
                case STA:case SLO:case RLA:case SRE:case RRA:case DCP:case ISB: case NOP:
                case SHA:
                    read(ctx, (addr & 0xff00) | ((addr + ctx->y) & 0xff));
                    break;
                default:
                    if(has_page_break(addr, addr + ctx->y)) {
                        read(ctx, (addr & 0xff00) | ((addr + ctx->y) & 0xff));
                    }
            }
            return addr + ctx->y;
        case SPEC:
            break;
    }
    return 0;
}

static void set_ZN(c6502* ctx, uint8_t value){
    ctx->sr &= ~(NEGATIVE | ZERO);
    ctx->sr |= ((!value)? ZERO: 0);
    ctx->sr |= (value & NEGATIVE);
}

static void fast_set_ZN(c6502* ctx, uint8_t value){
    ctx->sr |= ((!value)? ZERO: 0);
    ctx->sr |= (value & NEGATIVE);
}

static void push(c6502* ctx, uint8_t value){
    write(ctx, STACK_START + ctx->sp--, value);
}

static void push_address(c6502* ctx, uint16_t address){
    write(ctx, STACK_START + ctx->sp--, address >> 8);
    write(ctx, STACK_START + ctx->sp--, address & 0xFF);
}

static void push_address_(c6502* ctx, uint16_t address){
    write_mem(ctx->memory, STACK_START + ctx->sp--, address >> 8);
    write_mem(ctx->memory, STACK_START + ctx->sp--, address & 0xFF);
}

static uint8_t pop(c6502* ctx){
    return read(ctx, STACK_START + ++ctx->sp);
}

static uint8_t pop_(c6502* ctx){
    return read_mem(ctx->memory, STACK_START + ++ctx->sp);
}

static uint16_t pop_address(c6502* ctx){
    uint16_t addr = read(ctx, STACK_START + ++ctx->sp);
    return addr | ((uint16_t)read(ctx, STACK_START + ++ctx->sp)) << 8;
}

static uint16_t pop_address_(c6502* ctx){
    uint16_t addr = read_mem(ctx->memory, STACK_START + ++ctx->sp);
    return addr | ((uint16_t)read_mem(ctx->memory, STACK_START + ++ctx->sp)) << 8;
}

static uint8_t shift_l(c6502* ctx, uint8_t val){
    ctx->sr &= ~(CARRY | ZERO | NEGATIVE);
    ctx->sr |= (val & NEGATIVE) ? CARRY: 0;
    val <<= 1;
    fast_set_ZN(ctx, val);
    return val;
}

static uint8_t shift_r(c6502* ctx, uint8_t val){
    ctx->sr &= ~(CARRY | ZERO | NEGATIVE);
    ctx->sr |= (val & 0x1) ? CARRY: 0;
    val >>= 1;
    fast_set_ZN(ctx, val);
    return val;
}

static uint8_t rot_l(c6502* ctx, uint8_t val){
    uint8_t rotated = val << 1;
    rotated |= ctx->sr & CARRY;
    ctx->sr &= ~(CARRY | ZERO | NEGATIVE);
    ctx->sr |= val & NEGATIVE ? CARRY: 0;
    fast_set_ZN(ctx, rotated);
    return rotated;
}

static uint8_t rot_r(c6502* ctx, uint8_t val){
    uint8_t rotated = val >> 1;
    rotated |= (ctx->sr &  CARRY) << 7;
    ctx->sr &= ~(CARRY | ZERO | NEGATIVE);
    ctx->sr |= val & CARRY;
    fast_set_ZN(ctx, rotated);
    return rotated;
}

static uint8_t has_page_break(uint16_t addr1, uint16_t addr2){
    return (addr1 & 0xFF00) != (addr2 & 0xFF00);
}

