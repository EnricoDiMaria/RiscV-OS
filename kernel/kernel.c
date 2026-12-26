#include "kernel/kernel.h"
#include "kernel/kfunctions.h"
#include "lib/common.h"
#include "drivers/plic.h"
#include "drivers/UART.h"
#include "kernel/process.h"

/*temporary test payload: will become real user processes*/
/* struct process *proc_a, *proc_b;

void proc_a_entry(void) {
    printf("starting process A\n");
    while (1) {
        delay(30000);
        printc("ProcessA ");
        yield();
    }
}

void proc_b_entry(void) {
    printf("starting process B\n");
    while (1) {
        delay(30000);
        printc("ProcessB ");
        yield();
    }
}
*/

extern char _binary_shell_bin_start[], _binary_shell_bin_size[];

void kernel_main(void) {
    memset(__bss_start__, (char) 0, (size_t) (__bss_end__ - __bss_start__));
    allocator_init();

    PLIC_enable_interrupts_modules();

    printf("Hello World! RISC-V kernel in development...\n");
    printf("Test numero %d\n", 2);

    //PANIC("Something went wrong here... ");
    //printf("If you read this then something went even more wrong!");

    //paddr_t paddr0 = alloc_pages(2);
    //paddr_t paddr1 = alloc_pages(1);
    //printf("alloc_pages test: paddr0=%x\n", paddr0);
    //printf("alloc_pages test: paddr1=%x\n", paddr1);
    //in order to be sure that paddr0 is actually set to the start of free ram the following command can be used:
    //llvm-nm kernel.elf | grep __free_ram__

    process_init();
    
    //proc_a = create_process((uint64_t) proc_a_entry, sizeA);
    //proc_b = create_process((uint64_t) proc_b_entry, sizeB);
    
   /* create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
    
    yield();
    reaper();
    PANIC("switched to idle process"); */
    
    
    for (;;) {
    create_process(_binary_shell_bin_start, (size_t) _binary_shell_bin_size);
    yield();      // run userland; idle resumes HERE when nothing is runnable
    reaper();     // current == idle → reclaim every EXITED slot, safely
    }
    
    
    for (;;); //infinite loop

}

void syscall_handler(struct trap_frame *f) {
    switch (f->a0) {
        case SYS_PRINTC:
            printc((char) f->a1);
            break;
        case SYS_GETC:
            f->a0 = getc();
            break;
        case SYS_EXIT:
            printf("process %d exited\n", process_id());
            exit_process();
            yield();
            PANIC("unreachable");
            break;
        case SYS_YIELD:
            yield();
            break;
        default:
            PANIC("unexpected syscall a0=%x\n", f->a0);
    }
}

void trap_handler(struct trap_frame *f, uint64_t scause, uint64_t stval) {
    switch(((scause & 0x8000000000000000ULL) >> 63)) { //to check whether is interrupt or not (64th bit of mcause)
        case(0): //exception
        switch (scause & 0xFF) {
            case (2): //Illegal instruction
                PANIC("illegal instruction (addr=%x)\n", stval);
                break;
            case(7): //Store/AMO access fault
                if ((paddr_t) stval >= (paddr_t) __ram_end__) PANIC("out of memory: allocator ran past __ram_end__ (addr=%x)\n", stval);
                else PANIC("store access fault: write to unmapped address=%x, sepc=%x\n", stval, f->epc);
                break;
            case(8): //SCAUSE_ECALL in USER MODE
                syscall_handler(f);
                f->epc += 4;
                break;
            

            default: PANIC("synchronous exception scause=%x, stval=%x, sepc=%x\n", scause, stval, f->epc);
            


        }
        break;

        case(1): //external interrupt
        switch (scause & 0xFF) {
            case(9): //then it's Supervisor External Interrupt
                uint32_t ir = PLIC_interrupt_request();

                if (ir == 10) {
                    for (;;) { //to not call a interrupt for every single character
                    int iid = UART_interrupt_id();
                    if (iid == UART_IID_RX_AVAIL) {
                        while (UART_rReady()) {
                            uint8_t ch = UART->THR_RBR;
                            ch = (ch == '\r') ? '\n' : ch;
                            rbx_add(ch);      //for getchar
                            //printc(ch);       //to read on the terminal what I just typed
                            }
                        } 
                    else if (iid == UART_IID_TX_EMPTY) {
                        if (!buffer_is_empty()) UART->THR_RBR = buffer_next();
                        else UART_reset_o();} 
                    else break;
                    }
                }
        
                PLIC_interrupt_end(ir);
                break;
            
            default: PANIC("external exception scause=%x, stval=%x, sepc=%x\n", scause, stval, f->epc);
        
    }
        break;

        default: PANIC("unexpected trap scause=%x, stval=%x, sepc=%x\n", scause, stval, f->epc);
    }
}

