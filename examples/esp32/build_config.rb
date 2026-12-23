# PicoRuby for this example: the mruby VM, its compiler and mruby-pico-aot.
# No console, files or other hardware. components/picoruby runs it.
target = ENV.fetch('IDF_TARGET')

MRuby::CrossBuild.new(target) do |conf|
  conf.toolchain :gcc
  prefix, flags = {
    'esp32s3' => ['xtensa-esp32s3-elf-', %w[-mlongcalls]],
    'esp32p4' => ['riscv32-esp-elf-', %w[-march=rv32imafc_zicsr_zifencei -mabi=ilp32f]]
  }.fetch(target)
  conf.cc.command = "#{prefix}gcc"
  conf.linker.command = "#{prefix}gcc"
  conf.archiver.command = "#{prefix}ar"
  conf.cc.host_command = 'gcc'
  conf.cc.flags.concat(flags) << '-Wno-format'

  # What mruby-pico-aot needs of the VM
  conf.cc.defines << 'MRB_NO_BOXING' << 'MRB_INT64'
  conf.cc.defines << 'MRB_32BIT'
  # Sizes for a board
  conf.cc.defines << 'MRB_BASELINE_PROFILE=1' << 'KHASH_INITIAL_SIZE=16' << 'MRB_METHOD_CACHE_SIZE=64'
  conf.cc.defines << 'PM_ARENA_INITIAL_SIZE=2048' << 'PM_CONSTANT_POOL_MIN_CAPACITY=128'
  # A nesting of parentheses takes Prism about 1.6 KB of stack each; the task
  # of main.c has 64 KB. Deeper source is a syntax error.
  conf.cc.defines << 'PRISM_DEPTH_MAXIMUM=24'

  # The VM's memory comes from mrb_basic_alloc_func in main.c
  conf.picoruby(alloc_estalloc: false)
  conf.gem core: 'mruby-compiler'
  conf.gem File.expand_path('../..', __dir__)      # github: 'family-mruby/mruby-pico-aot'
end
