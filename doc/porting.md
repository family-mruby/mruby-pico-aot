# Adding a CPU or a platform

A CPU decides which instructions are written; a platform decides how memory comes to
run them. They are apart: a new board with a CPU that is already here needs a port
only.

| | knows | does not know |
|---|---|---|
| `compiler/` | Ruby, the types, the IR | any CPU |
| `backends/machine/` | 32-bit words, registers, one image with addresses to set | which CPU |
| `backends/<cpu>/` | its instructions, registers and calling convention | the platform |
| `src/` | mruby | the platform; the CPU only as a number |
| `ports/<platform>/` | memory, caches, address spaces | the compiler |

`test/layout.rb` looks for names that are on the wrong side.

## A CPU

1. `include/paot_cpu.h`: the next number and the compiler's macros that tell the CPU.
   Numbers are in compiled files and are never changed. If its code has to call
   functions that others do not need, a header `include/paot_rt_<cpu>.h` with these
   (`paot_rt_xtensa.h` is one), named there too.
2. `backends/<cpu>/`. For a 32-bit little-endian CPU with registers, use
   `backends/machine/`: write the function `method` (`paot_mach.h`), which appends one
   method's code with `paot_word`, and a `paot_regset`, which says what registers there
   are and which a call keeps. `backends/rv32/` is the simpler one to read. A method
   that cannot be made is refused with `paot_refuse` and stays Ruby.
3. `backends/paot_backend.c`: a row with name, number, functions, and `apart` when code
   runs at another address than it is read at.
4. `paot_sources.cmake`: the name in `PAOT_CPUS`, a list of its files, and the name in the
   `foreach`. `mrbgem.rake` and the tools read them from there.
5. Tests: `test/<cpu>_asm.c` prints every instruction the encoder can make, to be compared
   with what `as` makes, and a `MachineCode` in `test/machine.rb` says how to run a program
   for the CPU in QEMU. `tools/paotblob` needs an entry in `CPUS` for files made on a PC.

What the code has to keep:

- It is called as `paot_entry` (`include/paot_rt.h`) by the C calling convention, with the
  structures of that header laid out as a 32-bit C compiler does.
- It does not allocate, raise or call mruby. A failed check returns the number of
  its site; every loop looks at the stop flag.
- Results are those of the generated C to the last bit, exceptions included.
- A method and those it calls use at most `PAOT_MAX_STACK` bytes of stack.

## A platform

A directory `ports/<name>/` with functions for `paot_port` (`include/paot_bind.h`) and for the
`fn` of `paot_pool` (`compiler/paot_make.h`), its name in `PAOT_PORTS`, a list of its files and its
name in the `foreach` of `paot_sources.cmake`. Only files in `ports/` include the platform's
headers.

| | has to |
|---|---|
| `code_align` | be a multiple of the longest cache line; code gets whole lines |
| `code_runs_at` | give the address at which the CPU runs what is written at `code`, or NULL when that memory cannot run code. Leave it out when it is the same address |
| `code_ready` | make what was written visible to instruction fetch: write back the data cache, drop the instruction cache. False keeps the methods Ruby |

The code is put into memory of the VM. If that memory cannot run code, the VM's
allocator has to give memory that can.

## Running the tests

`ruby test/run.rb` without variables covers `compiler/` and the generated C. For machine
code set `PAOT_IMAGE` (or have the toolchain on `PATH`) and QEMU; `ruby test/run.rb rv32 xtensa language fuzz` is the
part that finds mistakes in a backend, and `make` compares the compiler as built for
the board with the one on the PC. The README lists the variables. A port has no test here:
the example, run on the board, is its test.

## WebAssembly

It does not fit into the above, and nothing is prepared for it.

- A module has no addresses of its own code and no registers. `backends/machine/` is of no
  use: a backend for it would write from the IR directly, as `backends/c/` does.
- `paot_port` takes one contiguous image, adds an address to words in it and jumps
  into it. A wasm program cannot do that. It has to hand a module to its host
  (`WebAssembly.Module` in a browser), let it import the memory and the function table, and
  call through a table index. That is another way in beside `paot_load_made`, not another
  `ports/` directory.
- `emit` of `paot_backend` could return a module's bytes, but its head (relocations, image
  size, unit) would have no meaning.
