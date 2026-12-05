# Step-by-Step Memory Maps Analysis

This document provides explicit, step-by-step memory maps for `stack_example.c` and `aliasing_example.c`, distinguishing between **stack** and **heap** memory, tracking **variable lifetimes** and **pointer aliasing**, and documenting corrections made to an initial AI-generated explanation.

---

## 1. Program 1: `stack_example.c`

### Overview
`stack_example.c` uses recursion (`walk_stack`) and helper calls (`dump_frame`) to demonstrate how **stack frames** are pushed onto and popped from the call stack. **Zero heap memory** (`malloc`/`calloc`/`realloc`) is allocated in this program; every variable resides strictly in **stack memory** (with string literals like `"enter"` and `"exit"` stored in read-only data segment `.rodata`).

### Key Execution Points & Stack Frame Lifecycle

| Step | Execution Point | Active Stack Frames (Bottom → Top) | Local Variables & Values | Lifetime & Memory Behavior |
| :--- | :--- | :--- | :--- | :--- |
| **1** | `main()` enters | `main` | No local variables declared in `main`. | `main` frame lives for the entire duration of the program until `return 0;`. |
| **2** | `walk_stack(0, 3)` called | `main` → `walk_stack(0)` | `depth = 0`, `max_depth = 3`, `marker = 0` | A new stack frame is pushed for `depth = 0`. `&marker` belongs exclusively to this frame. |
| **3** | `dump_frame("enter", 0)` called | `main` → `walk_stack(0)` → `dump_frame` | `label` (points to `"enter"` in `.rodata`), `depth = 0`, `local_int = 100`, `local_buf = "A\0"`, `p_local = &local_int` | `dump_frame` pushes a fresh stack frame at a lower memory address than `walk_stack(0)`. `p_local` aliases `local_int` within this frame. |
| **4** | `dump_frame("enter", 0)` returns | `main` → `walk_stack(0)` | `depth = 0`, `marker = 0` | **Lifetime ends:** The stack frame for `dump_frame` is popped. `local_int`, `local_buf`, and `p_local` cease to exist. |
| **5** | Recursive calls `walk_stack(1)` → `(2)` → `(3)` | `main` → `walk_stack(0)` → `walk_stack(1)` → `walk_stack(2)` → `walk_stack(3)` | Four distinct instances of `depth` (`0, 1, 2, 3`) and `marker` (`0, 10, 20, 30`), each at a distinct stack address. | Each recursive call pushes an independent stack frame. Modifying `marker` in `depth = 3` has zero effect on `marker` in `depth = 0`. |
| **6** | `dump_frame("enter", 3)` enters & returns | `main` → `walk_stack(0..3)` → `dump_frame` | `local_int = 103`, `local_buf = "D\0"`, `p_local = &local_int` | Frame is pushed below `walk_stack(3)`, prints addresses, and is immediately popped on return. |
| **7** | Unwinding: `dump_frame("exit", 3)` called | `main` → `walk_stack(0..3)` → `dump_frame` | `local_int = 103`, `local_buf = "D\0"`, `p_local = &local_int` | Because `walk_stack(3)` has not returned yet, `dump_frame("exit", 3)` reuses the exact stack memory region previously occupied by `dump_frame("enter", 3)`, resulting in identical stack addresses (`&local_int`, `local_buf`) for both calls at the same depth. |
| **8** | `walk_stack(3)` → `(0)` return | `main` | All `walk_stack` frames popped. | As each recursive call finishes, its stack frame is destroyed in LIFO (Last-In, First-Out) order until control returns to `main()`, which exits with `0`. |

### Key Takeaways for `stack_example.c`
* **Stack vs. Heap:** 100% stack-allocated automatic variables. No dynamic heap allocation occurs.
* **Stack Frame Reuse:** Calling `dump_frame("enter", d)` and later `dump_frame("exit", d)` from the same `walk_stack(d)` frame places both `dump_frame` activations at the exact same stack offset, illustrating how stack memory is deterministically reclaimed and reused upon function return.

---

## 2. Program 2: `aliasing_example.c`

### Overview
`aliasing_example.c` demonstrates **dynamic heap allocation**, **pointer aliasing** (two pointers storing the exact same heap address), **ownership confusion**, and **Use-After-Free (UAF)** undefined behavior.

### Step-by-Step Memory Map (Stack vs. Heap)

| Step | Code Action | Stack State | Heap State | Aliasing & Lifetime Analysis |
| :--- | :--- | :--- | :--- | :--- |
| **1** | `main()` initializes locals | `main` frame: `a = NULL (0x0)`, `b = NULL (0x0)`, `n = 5` | Empty (no heap blocks allocated). | `a` and `b` are stack-allocated pointer variables initialized safely to `NULL`. |
| **2** | `make_numbers(5)` allocates memory | `main` frame (`a=0x0, b=0x0, n=5`) → `make_numbers` frame: `n = 5`, `i = 0..5`, `arr = 0x5555...2a0` | **Block H1** allocated (`5 * sizeof(int)` = **20 bytes** at `0x5555...2a0`), populated with `[0, 11, 22, 33, 44]`. | `arr` on `make_numbers`'s stack owns Block H1 during initialization. |
| **3** | `make_numbers(5)` returns `arr` to `a` | `make_numbers` frame is **popped** (`i` and `arr` are destroyed). `main` frame: `a = 0x5555...2a0`, `b = NULL`, `n = 5` | **Block H1** (`20 bytes` at `0x5555...2a0`) **remains alive** on the heap: `[0, 11, 22, 33, 44]`. | **Lifetime contrast:** Even though `arr` (a stack variable) died when `make_numbers` returned, Block H1 persists on the heap. Ownership transfers to `main`'s pointer `a`. |
| **4** | `b = a;` | `main` frame: `a = 0x5555...2a0`, `b = 0x5555...2a0`, `n = 5` | **Block H1** (`20 bytes` at `0x5555...2a0`): `[0, 11, 22, 33, 44]`. | **Pointer Aliasing Created:** `a` and `b` now hold the exact same heap address (`0x5555...2a0`). Neither owns an independent copy; both alias Block H1 (`a[2] == 22` and `b[2] == 22`). |
| **5** | `free(a);` | `main` frame: `a = 0x5555...2a0` (dangling), `b = 0x5555...2a0` (dangling), `n = 5` | **Block H1 (`0x5555...2a0`) is DEALLOCATED.** Its 20-byte lifetime ends and the allocator reclaims the chunk (writing allocator metadata/freelist pointers into the freed payload). | **Critical Bug (Dangling Alias):** Calling `free(a)` ends the lifetime of Block H1 for **all** aliases, not just `a`. Both `a` and `b` still store `0x5555...2a0`, making `b` a **dangling pointer**. |
| **6** | `printf("reading b[2]=%d\n", b[2]);` | `main` frame unchanged (`b = 0x5555...2a0`). | Block H1 is unallocated; bytes at offset `+8` (`b[2]`) were overwritten by `glibc` heap freelist metadata upon `free()`. | **Use-After-Free (Invalid Read):** Dereferencing `b[2]` reads freed heap memory, producing corrupted allocator metadata (observed at runtime as `2043090560` instead of `22`). |
| **7** | `b[3] = 1234;` | `main` frame unchanged (`b = 0x5555...2a0`). | Offset `+12` (`b[3]`) inside freed Block H1 is overwritten with `1234`. | **Use-After-Free (Invalid Write):** Writing to `b[3]` corrupts freed heap memory (potentially corrupting allocator structures). Although the OS did not immediately raise `SIGSEGV` because the page remained mapped to the process, this is **undefined behavior**. |
| **8** | `return 0;` | `main` frame popped. | Process terminates; OS reclaims process virtual address space. | Program exits normally despite severe memory corruption. |

---

## 3. Critical Review of AI-Generated Explanations (Documented Correction)

### What the AI Initially Generated (Incorrect / Incomplete)
When asked to explain `aliasing_example.c` at the `free(a)` and `b[2]` steps, the AI initially stated:
> *"At `free(a)`, the pointer `a` is freed and becomes invalid, while `b` still holds the old address and points somewhere invalid. Reading `b[2]` prints garbage or crashes because `b` is out of scope."*

### Why This AI Explanation Was Wrong and Misleading
1. **Confused Variable Scope with Heap Lifetime:** The AI claimed `b` is *"out of scope"*. That is factually false: `b` is a local variable in `main()` and remains **in scope** (and valid as a stack variable holding an address) until `main()` returns. What ended at `free(a)` was the **heap lifetime** of the 20-byte object at address `0x5555...2a0`, not the stack lifetime or scope of `b`.
2. **Misstated What `free(a)` Operates On:** Saying *"the pointer `a` is freed"* is inaccurate. `free()` does not destroy or modify the stack variable `a`; it deallocates the **heap block** whose address was passed to `free()`.
3. **Vague Description ("points somewhere invalid"):** Saying `b` *"points somewhere invalid"* hides the exact mechanism. `b` still holds the exact virtual address of the former heap chunk (`0x5555...2a0`), which is still mapped in the process's heap segment—explaining why `b[2]` printed `2043090560` (overwritten `glibc` allocator metadata) and `b[3] = 1234` succeeded without triggering an immediate `SIGSEGV`.

### My Corrected Explanation
> *"Calling `free(a)` deallocates the 20-byte heap block at `0x5555...2a0`, ending that heap allocation's lifetime while leaving both stack pointers `a` and `b` in scope and still storing `0x5555...2a0`. Because `b` is an alias for `a`, `b` immediately becomes a **dangling pointer** to freed heap memory. Subsequent access via `b[2]` is a **Use-After-Free invalid read** that reads `glibc` freelist metadata written into the freed chunk (printing `2043090560`), and `b[3] = 1234` is a **Use-After-Free invalid write** that corrupts freed heap memory."*
