# The lists of paot_sources.cmake for Ruby
module PaotSources
  TEXT = File.read(File.expand_path("../paot_sources.cmake", __dir__))
  LISTS = TEXT.scan(/^set\(PAOT_(\w+)_SRCS\n(.*?)^\)/m).to_h { |name, text| [name.downcase.to_sym, text.split] }.freeze
  # A backend each
  CPUS = TEXT[/^set\(PAOT_CPUS (.*)\)/, 1].split.map(&:to_sym).freeze
  # The compiler with the backends of all CPUs. Which is used is decided where
  # it is compiled; the others are not linked (backends/paot_backend.c)
  MAKE = [:compiler, :backend, :machine, *CPUS].freeze
  # Where their headers are
  DIRS = ["include", "compiler", "backends", "backends/machine", *CPUS.map { |c| "backends/#{c}" }].freeze

  # Paths from the top of this repository
  def self.[](*names) = names.flat_map { |n| LISTS.fetch(n) }
end
