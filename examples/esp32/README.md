# Example for ESP-IDF

[main/program.rb](main/program.rb) has four marked methods. [main/main.c](main/main.c) runs them on
mruby, makes machine code of them on the board, runs them again and prints both
times and whether the answers agree. It needs an ESP32-S3 or ESP32-P4 with PSRAM and a
serial console; no display, no files.

PicoRuby is used as it is, without a patch. Its commit is the one this was built with.

## Build

ESP-IDF v5.5, and `ruby`, `rake` and `gcc` for the PC:

```sh
cd examples/esp32
git clone https://github.com/picoruby/picoruby
git -C picoruby checkout 39c6c132
git -C picoruby submodule update --init mrbgems/mruby-compiler mrbgems/mruby-bin-mrbc mrbgems/picoruby-mruby/lib/mruby
git -C picoruby/mrbgems/mruby-compiler submodule update --init lib/prism

idf.py set-target esp32p4        # or esp32s3
idf.py flash monitor
```

`PICORUBY_DIR` in the environment names another place for PicoRuby. All that is built
goes to `build/`.

See `sdkconfig.defaults.esp32p4` for chips before revision 3, and `sdkconfig.defaults.esp32s3`
for modules with 2 MB of PSRAM.

## Output

One round, every ten seconds. On an ESP32-S3 at 240 MHz with octal PSRAM at 80 MHz:

```
PSRAM free: 8386156 bytes
make: status 0, 4 methods, 2928 bytes; prism 16094 us, compile 5012 us, generate 7331 us; 51 KB at most
4 methods are native
                ruby us  native us   times  answers
move              51643       2329    22.2  agree (7.79826e+06, 7.79826e+06)
mandelbrot       148040       4209    35.2  agree (1.40922e+06, 1.40922e+06)
smooth            48517       3326    14.6  agree (-18.75, -18.75)
add               13990      14451     1.0  agree (1.999e+06, 1.999e+06)
example: ok
```

and on an ESP32-P4 at 400 MHz:

```
move              37346       1021    36.6  agree (7.79826e+06, 7.79826e+06)
mandelbrot       100477       1617    62.1  agree (1.40922e+06, 1.40922e+06)
smooth            36754       2165    17.0  agree (-18.75, -18.75)
add                7907       9043     0.9  agree (1.999e+06, 1.999e+06)
```

The free PSRAM is the same in every round. `add` is there to show a method that is too
short: it gains nothing.

## Files

| | |
|---|---|
| `build_config.rb` | PicoRuby: mruby, its compiler and this gem |
| `components/picoruby/` | runs PicoRuby's rake for `libmruby.a` and gives its options to `main.c` |
| `main/` | the program |
