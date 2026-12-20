/*
    E-comOS Kernel - A Microkernel for E-comOS
    Copyright (C) 2025,2026	 Saladin5101

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU Affero General Public License as published
    by the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of

    You should have received a copy of the GNU Affero General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#ifndef KERNEL_SCHED_H
#define KERNEL_SCHED_H

#include <kernel/io_caps.h>
#include <kernel/ipc.h>
#include <stdint.h>
/* The fuck macros must add because the fuck thread always blocked */
#define BLOCK_REASON_NONE 0
#define BLOCK_REASON_IPC_WAIT 1
#define BLOCK_REASON_IPC_SEND 2

typedef enum {
	THREAD_READY,
	THREAD_RUNNING,
	THREAD_BLOCKED,
	THREAD_STOPPED,
	THREAD_TERMINATED
} thread_state;

typedef struct thread {
	uint32_t id;
	thread_state state;
	uintptr_t stack_ptr;
	uintptr_t syscall_stack_top;
	uintptr_t user_rsp;
	uintptr_t user_entry;
	uint8_t syscall_active;
	uint32_t priority;
	int credit;
	uint32_t io_capabilities;
	uint8_t block_reason;
	int32_t last_error;
	void* stack_base;
	uint32_t stack_pages;
	union {
		uint8_t irq_num;
	} block_data;
	uint64_t gs_base; /* Per-thread user GS base (IA32_GS_BASE) */
	/* Just for that fuck ebts can run. */
	ipc_message_t* ipc_queue[IPC_MAX_QUEUE_SIZE];
	uint32_t ipc_head;
	uint32_t ipc_tail;
	uint32_t ipc_count;
} Thread;

void sched_init(void);
int sched_create_thread(void (*entry_point)(void));
int sched_create_user_thread(uintptr_t entry_point, uintptr_t user_rsp,
	                         uint32_t io_capabilities);
void sched_kill_current(void);
void sched_wake_blocked_senders(void);
void sched_yield(void);
void sched_schedule(void);
void sched_account_tick(void);
int sched_set_credit(uint32_t tid, int credit);
int sched_abort_thread(uint32_t tid);
int sched_stop_thread(uint32_t tid);
int sched_continue_thread(uint32_t tid);
int sched_free_terminated_thread(uint32_t tid);
Thread* sched_get_thread_by_tid(uint32_t tid);
int sched_count_runnable_threads(void);
Thread* sched_get_current_thread(void);
uint32_t sched_get_current_tid(void);

#endif
