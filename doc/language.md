# The language of marked methods

What can be written in a method marked `# @native`, and what it does. The rule
behind it: a method gives the same result as mruby does, or it is refused with
a reason, or it raises. It does not give a different answer silently. All
differences are in chapter 5.

## 1. Marks and types

```ruby
class Ship
  # @rbs @x: Array[int32]
  # @rbs @vx: Array[int32]
  # @rbs @count: int32

  # @native
  #: (int32) -> void
  def step(n)
    i = 0
    while i < n
      @x[i] += @vx[i]
      i += 1
    end
    @count += 1
  end
end
```

- A line `# @native` and a line `#:` with the types come directly above `def`.
  Without `#:` the method is refused.
- The type of an instance variable is a line `# @rbs @name: type` in the class. Only
  those that marked methods use are needed.
- The type of a local variable comes from its first assignment: `int32` for an
  integer, `float32` for a Float. For another width, end that line with `#: int64`.

| Type | |
|---|---|
| `int32` | the usual integer; `Integer` means the same |
| `uint32` | 0 to 4,294,967,295, for hashes and random numbers |
| `int64` | the width of mruby's own integers; slower than `int32` on 32-bit CPUs |
| `float32` | single precision. `Float` is refused, so that the difference in width is seen by who writes it |
| `bool` | An integer as a condition is refused: 0 is true in Ruby, and it is mostly a mistake |
| `Array[int32]`, `Array[int64]`, `Array[float32]`, `Array[bool]` | mruby's array, read and written in place. An element of `Array[bool]` that is not `true` or `false` (`nil` included) is a `TypeError` |
| `String` | bytes: `getbyte`, `setbyte` and `bytesize` only |
| `void` | for the result only: Ruby gets `nil`. The last expression and `return` may be `nil` |

Floats in arrays stay double; they are rounded to single precision when read.

### Integers and Floats

- An integer where a `float32` is expected becomes a Float: arguments, instance
  variables, elements, local variables, results. `[0, 0.5, 1]` can be read as it
  is. Elements are written as Floats. Integers beyond 16,777,216 (2 to the 24th)
  are rounded.
- A Float where an integer is expected is refused: a `TypeError` when it comes from
  the caller or an array, a refusal when it is in the method. Write `to_i`.

## 2. Width and overflow

1. Expressions are computed in 64 bits. The compiler uses 32 where it can tell
   that they are enough.
2. A value is checked when it is stored: a local variable, an element, an
   instance variable, an argument or a result that does not fit its type raises.
3. Beyond 64 bits it raises too, as mruby does (`RangeError`).
4. `<<`, `>>`, `/` and `%` give Ruby's results for negative numbers.

So most fixed-point code needs no change:

```ruby
y = (a * b) >> 15               # 64 bits in between; the result has to fit
z = (a * b + c * d) >> 8
s = (s * 1103515245 + 12345) & 0x7fffffff
```

When a value does not fit, there are three ways to write it. All are ordinary
Ruby with the same answer on mruby:

| Case | Way | Example |
|---|---|---|
| a state of full 32 bits (FNV, xorshift) | a `uint32` variable, masked | `h = (h * 16777619) & 0xffffffff #: uint32` |
| sums, sums of squares | `int64` for that variable | `sum = 0 #: int64` |
| a product that is scaled down later | scale it in the same expression | `q = (a * b) >> 15` instead of `p = a * b` and `q = p >> 15` |

For C's wrapped signed value: `((v + 0x80000000) & 0xffffffff) - 0x80000000`.

The exception says where, what and how to change it:

```
Ship#step line 12: 3000000000 does not fit int32 (sum). Declare it "#: int64", or mask it with & 0xffffffff
```

A wrong type in an argument or an instance variable is found before the method
starts, so that message has the name but no line.

A method that raised is not run again as Ruby: it may have written half of an
array, and would do so twice.

## 3. Instance variables

- `int32`, `uint32`, `int64`, `float32` and `bool` can be read and written, and so can the
  contents of arrays and Strings. Putting another array into the variable
  (`@a = other`) is refused.
- Numbers are read when the method starts and written back once, when it ends
  normally. Marked methods it calls see each other's changes.
- After an exception, numbers are as before the call. Arrays and Strings keep what
  was written up to there.
- A value of another kind than declared (`nil` included) is a `TypeError` before
  anything is computed.
- A method that writes to a frozen object or array raises `FrozenError` before it
  starts.

## 4. What can be written

| | |
|---|---|
| Arithmetic | `+ - * / % & \| ^ ~ << >>`, unary `-`, `abs`, `to_i`, `to_f`, `Math.sqrt`. Not `divmod` |
| Comparison, logic | `== != < <= > >=`, `&& \|\| !` (bool only) |
| Assignment | `=`, `+=` and the like, `a[i] += x`. Not `\|\|=`, not several at once |
| Control | `if`, `elsif`, `else`, `unless`, modifiers, `? :`, `while`, `until`, `break` and `next` without a value, `return` |
| Arrays | `a[i]`, `a[i] = x`, `a.size`, `a.length`. A negative index counts from the end |
| Calls | marked methods of the same class and file, without `self`. No recursion |
| Constants | integers, Floats, arrays of numbers (read only); chapter 7 |

- The last expression is the result.
- An array or String that is an argument or an instance variable can be returned:
  it is the same object. New ones cannot be made.
- `nil` and `nil?` are refused except as the result of `void`. Compare `i < a.size` before
  reading instead of testing for `nil` afterwards.
- A constant that does not fit (`x = 3000000000`) is refused when compiling.
- An integer and a Float together give a `float32`; an `int64` is rounded.
- Everything else is refused with its line and the reason, and that method stays
  Ruby.

## 5. Differences from mruby

| | mruby | machine code |
|---|---|---|
| a stored value does not fit its type | 64 bits | `RangeError` |
| Floats | double | single precision: results differ slightly |
| division and `%` of an integer that came where a `float32` is declared | of integers (`1 / 2` is 0) | of Floats (0.5). With `x / 2.0` both are of Floats |
| reading outside an array or String | `nil` | `IndexError` |
| writing outside an array | the array grows | `IndexError` |
| numbers in instance variables after an exception | changed up to there | as before the call |
| a method or constant defined again later, a constant array changed, a method overridden in a subclass | the new one is used | machine code goes on with what was there when it was made |
| the result of a `void` method | the last expression | `nil` |

Integer division by 0 is a `ZeroDivisionError` in both.

## 6. Being stopped

Every loop looks at a flag that the program may give (`paot_port.stop`). When it is
set, the method ends without writing back the numbers, and returns `nil` whatever
its type is.

## 7. Constants of other classes and files

Constants of the same class in the same file can always be used. For others, the
program passes `paot_make` a way to look them up; `paot_const.h` has one for a running
mruby, which finds what is defined at that moment.

- The order is Ruby's: the enclosing classes and modules from the inside, then
  the superclasses and included modules, then the top level. `Art::EARTH` and
  `::EARTH` work.
- Only integers, Floats and arrays of numbers. A constant that is not defined yet,
  of another kind, an empty array, a Float that is not finite or one waiting for
  `autoload` refuses the method. `const_missing` is not called and no file is read.
- A marked method can call only those in the same file, also when another file
  opens the same class. The `# @rbs` lines belong in each file that uses them.

To make on a PC the same code as on the board, give the constants as text:

```sh
ruby tools/paotconsts art.rb map.rb > consts.txt
ruby tools/paotc map.rb --rv32 --consts consts.txt -o map.img
```
