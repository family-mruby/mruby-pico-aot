# mruby-pico-aot

An mrbgem that turns marked numeric methods of a Ruby program into machine code.
The compiler is small enough to run on a microcontroller: a program there reads a
`.rb`, compiles the marked methods, and puts them in place of the Ruby ones. The
rest of the program stays on the mruby VM. No C compiler and no PC are involved.

```ruby
class Ship
  # @rbs @x: Array[int32]
  # @rbs @vx: Array[int32]

  # @native
  #: (int32) -> void
  def step(n)
    i = 0
    while i < n
      @x[i] += @vx[i]
      i += 1
    end
  end
end
```

The marks are comments. Where this gem is absent, or refuses the method, the
same file runs as Ruby.

[Japanese](README.ja.md) / [The language](doc/language.md) / [Adding a CPU or a platform](doc/porting.md) /
[An example for ESP-IDF](examples/esp32/)

## State

Experimental. It is used by [Family mruby](https://github.com/family-mruby), which is
one example of a program around it. The C interface and the language may change.

## Where it helps and where it does not

It helps methods that spend their time in loops over integers, 32-bit floats and
arrays of them: FFT, ray casting, particles, filters, fixed-point geometry.

It does not help

- short methods. A call from Ruby costs about as much as the VM's own call, so a
  method of a few operations gets no faster, or slower.
- programs whose time goes into drawing, I/O, strings, hashes, blocks or making
  objects. None of these can be written in a marked method.
- programs that have to start at once: compiling takes time at every start.

## CPUs

| CPU | |
|---|---|
| RV32IMAFC, ilp32f | ESP32-P4 |
| Xtensa LX7 with FPU, windowed ABI | ESP32-S3 |
| x86-64 | through generated C and gcc, for the tests |

## Requirements

- mruby with `MRB_NO_BOXING` and `MRB_INT64`. The code reads mruby's values directly.
  Other settings do not compile.
- mruby's VM as in PicoRuby (`conf.picoruby`), with its `mruby-compiler` gem, whose
  Prism this gem uses. PicoRuby's other VM (mruby/c) is not supported.
- memory that can run code. On the ESP32-P4 and the ESP32-S3 this is PSRAM: the
  VM's memory must be there, since the code is put into it.
- memory to compile in, given back afterwards: about 14 times the size of the
  source, or more for many methods (table below).
- 32 KB of stack for compiling. The tests use up to 24 KB on the ESP32-P4 and 28 KB on
  the ESP32-S3; what is nested too deeply is refused.
- flash: 103 KB (ESP32-P4), 94 KB (ESP32-S3), without Prism.

## Use as an mrbgem

In the build config of PicoRuby:

```ruby
conf.cc.defines << 'MRB_NO_BOXING' << 'MRB_INT64'
conf.picoruby
conf.gem core: 'mruby-compiler'
conf.gem github: 'family-mruby/mruby-pico-aot'
```

`mruby-compiler` has to be named before this gem. In a build without it only the
binding (`include/paot_bind.h`) is built: enough to load files of machine code made
on a PC (`tools/paotblob`), not to compile.

The gem does nothing by itself; the program calls it. With an `mrb` that has run
the source once, so that its classes exist:

```c
#include "paot_bind.h"
#include "paot_make.h"
#include "paot_prism.h"

paot_pool pool = { .fn = my_realloc, .limit = 1024 * 1024 };
paot_made made;
paot_prism_lend(&pool);              /* Prism's memory comes from the pool, too */
paot_make(&pool, source, length, NULL, NULL, note, NULL, &made);
paot_prism_lend(NULL);
if (made.head) paot_load_made(mrb, made.head, &port, &replaced);
paot_pool_free(&pool);
```

`note` receives what was refused, with line and reason. `port` says how written
memory becomes code; for the ESP32 chips `ports/esp32/` has these functions, to be
compiled with the program because they need ESP-IDF's headers.
[examples/esp32/main/main.c](examples/esp32/main/main.c) is a whole program.

When several tasks of a program compile Ruby at the same time, add
`MRC_USE_THREAD_LOCAL` to the defines: without it the pool lent to Prism is lent for
all of them.

While `port.count` is set, `PicoAOT.stats` returns `[[method, calls, microseconds], ...]`.
With `port.verify` each call runs both ways and differences are logged; that is for
development, as it is slower than Ruby alone.

A build without mruby's build system can `include()` `paot_sources.cmake`: it takes the
CPU and the port and gives the lists of sources. Prism then needs an allocator that calls `paot_pool_realloc`
(`compiler/paot_make.h`).

### Prism's allocator

mruby-compiler's Prism takes its memory from the VM and ends the program when
there is none. This gem puts a header of its own (`prism/prism_xallocator.h`) in front of
mruby-compiler's when Prism is compiled. It passes everything on to the original,
except while a pool is lent. No source of PicoRuby is changed.

## Measured

ESP32-P4 at 400 MHz and ESP32-S3 at 240 MHz, VM and code in PSRAM. Times are of
one call; a range is what repeated runs gave.

Single methods:

| Method | CPU | mruby | machine code |
|---|---|---|---|
| FFT, Q15, 512 points | P4 | 142.9 ms | 1.20 ms (the same in C by gcc: 1.17 ms) |
| | S3 | 124 ms | 3.75-4.15 ms |
| Ray casting of a view, float32 | P4 | 14.1 ms | 0.11 ms |
| Particles | P4 | 6.6 ms | 0.35 ms |
| Sum of 16 elements | P4 | 253 us | 8.9 us |
| A step of a controller (angle from two sensors, PID), float32 | S3 | 30-32 us | 11.6-16 us |
| An empty method | S3 | 3.5-7.3 us | 3.8-4.1 us |

Whole frames of existing games, the same program with its marked methods as Ruby and
as machine code:

| | mruby / machine code |
|---|---|
| three programs, P4 | 1.8, 1.2-1.3 and 1.2 times faster |
| one program, S3 | 1.8 times faster |

The frame gains much less than the methods, because drawing and the Ruby around
the methods stay as they were. To be marked, the loops of these games had to be
rewritten in part. That is not in the numbers above: it made the frames 1.0 to 2.0
times faster by itself, as Ruby.

What it costs at each start:

| Source | CPU | Time | Memory while compiling |
|---|---|---|---|
| 6 methods | P4 | 40-77 ms | |
| 41 KB | P4 | 159 ms | 543 KB |
| 64 KB, 259 methods | P4 | 1,130 ms | 1,530 KB |
| the programs measured on the S3 | S3 | 153-218 ms | 189-333 KB |

## Tests

They run on a PC with gcc and CRuby, and need the Prism version that PicoRuby has:

```sh
git clone --depth 1 --branch v2.1.0 https://github.com/ruby/prism vendor/prism
ruby test/run.rb
```

This compares generated C with CRuby. More is compared when these are given, and
skipped with a message when not:

| Variable | |
|---|---|
| `PAOT_MRUBY`, `PAOT_MRUBY_SRC` | an mruby built for the PC with `MRB_NO_BOXING` and `MRB_INT64`, and its source tree |
| `PAOT_IMAGE` | a docker image with ESP-IDF behind `$IDF_PATH/export.sh`: runs the machine code in QEMU. The ESP32-P4's also needs `qemu-riscv32-static` |
| `PAOT_PRISM` | another Prism checkout |

`ruby tools/paotc file.rb -o file.c` shows the C of a file's marked methods;
`--rv32` and `--xtensa` write the machine code.

## Files

| | |
|---|---|
| `src/`, `include/` | putting the code into a running mruby |
| `compiler/` | Ruby to an intermediate form, for any CPU |
| `backends/` | from that to the machine code of a CPU (`rv32/`, `xtensa/`), or to C (`c/`) |
| `prism/` | memory for Prism, as an mrbgem |
| `ports/` | memory that runs code, for each platform: `esp32/` is ESP-IDF |
| `tools/`, `test/` | on the PC |
| `paot_sources.cmake` | the list of the sources |

## Similar things

- MicroPython's `@micropython.native` and `@micropython.viper` compile marked functions on
  the board as well; viper has machine integers and pointers, without checks for
  overflow and bounds. This gem raises an exception there.
- A C extension (an mrbgem of one's own) has none of the restrictions of the
  language here, and needs a toolchain and new firmware for each change.

## License

MIT. See [LICENSE](LICENSE).
