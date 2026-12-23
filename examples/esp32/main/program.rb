# What main.c runs twice: as Ruby, then with the marked methods as machine
# code. Without mruby-pico-aot the marks are comments.
class Kernels
  # @rbs @level: float32

  def initialize
    @level = 0.0
  end

  # Points that move and turn back at the edge
  # @native
  #: (Array[int32], Array[int32], int32) -> int32
  def move(pos, vel, edge)
    turned = 0
    i = 0
    while i < pos.size
      p = pos[i] + vel[i]
      if p < 0 || p >= edge
        vel[i] = -vel[i]
        turned += 1
      else
        pos[i] = p
      end
      i += 1
    end
    turned
  end

  # A row of the Mandelbrot set in fixed point, 12 bits after the point
  # @native
  #: (Array[int32], int32) -> void
  def mandelbrot(row, ci)
    i = 0
    while i < row.size
      cr = i * 12288 / row.size - 8192
      x = 0
      y = 0
      n = 0
      while n < 50 && x * x + y * y < 67_108_864
        t = ((x * x - y * y) >> 12) + cr
        y = ((x * y) >> 11) + ci
        x = t
        n += 1
      end
      row[i] = n
      i += 1
    end
  end

  # A low-pass filter over an array of Floats
  # @native
  #: (Array[float32], Array[float32], float32) -> float32
  def smooth(input, output, k)
    level = @level
    i = 0
    while i < input.size
      level += (input[i] - level) * k
      output[i] = level
      i += 1
    end
    @level = level
    level
  end

  # Too short to gain much: most of the time goes into the call
  # @native
  #: (int32, int32) -> int32
  def add(a, b)
    a + b
  end
end

class Example
  NAMES = [:move, :mandelbrot, :smooth, :add]

  def initialize
    @k = Kernels.new
    @pos = Array.new(500) { |i| i * 37 % 1000 }
    @vel = Array.new(500) { |i| i % 13 - 6 }
    @row = Array.new(64, 0)
    @input = Array.new(500) { |i| (i * 7919 % 200 - 100) / 8.0 }
    @output = Array.new(500, 0.0)
  end

  # These are timed. Each leaves in @done what it has computed.
  def move
    turned = 0
    10.times { turned += @k.move(@pos, @vel, 1000) }
    @done = [turned] + @pos
  end

  def mandelbrot
    8.times { |i| @k.mandelbrot(@row, i * 1024 - 4096) }
    @done = @row
  end

  def smooth
    10.times { @k.smooth(@input, @output, 0.125) }
    @done = @output
  end

  def add
    s = 0
    i = 0
    while i < 2000
      s = @k.add(s, i)
      i += 1
    end
    @done = [s]
  end

  # Not timed: one number that depends on all of it, to compare
  def answer
    @done.inject(0) { |s, v| v.is_a?(Float) ? s + v : (s * 31 + v) & 0xffffff }
  end
end
