require_relative 'tools/sources'

MRuby::Gem::Specification.new('mruby-pico-aot') do |spec|
  spec.license = 'MIT'
  spec.authors = ['Katsuhiko Kageyama']
  spec.summary = 'Marked numeric Ruby methods as machine code, made on the board'

  # src/ is built by itself: what calls the machine code. The compiler needs
  # Prism, and takes the one of the build's mruby-compiler; a build without it
  # gets src/ only. The gem calls nothing by itself: the program does, with
  # include/paot_bind.h and compiler/paot_make.h (README.md). The VM must have
  # MRB_NO_BOXING and MRB_INT64.
  compiler = build.gems['mruby-compiler']
  if compiler && File.directory?("#{compiler.dir}/lib/prism")
    spec.add_dependency 'mruby-compiler'
    cc.include_paths.concat([*PaotSources::DIRS, 'prism'].map { |d| "#{dir}/#{d}" })
    cc.include_paths << "#{build.build_root}/prism/include" << "#{compiler.dir}/lib/prism/include"
    PaotSources[*PaotSources::MAKE, :prism].each do |f|
      spec.objs << objfile("#{build_dir}/#{f.pathmap('%X')}")
    end
    # Prism is compiled with prism/prism_xallocator.h in front of the
    # compiler's own. A gem that is not set up yet copies the build's paths.
    (compiler.bins ? compiler : build).cc.include_paths.unshift("#{dir}/prism")
  end
end
