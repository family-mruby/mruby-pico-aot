# mruby-pico-aot

Ruby のプログラムのうち、印を付けた数値計算のメソッドだけを機械語にする mrbgem です。
コンパイラはマイコンの上で動きます。プログラムが `.rb` を読み、印の付いたメソッドをその場で
機械語にして、元のメソッドと差し替えます。残りは mruby の VM で動きます。C コンパイラも PC も使いません。

正の文書は英語の [README.md](README.md) です。この文書はその要約です。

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

印はコメントです。この gem が無い環境でも、断られたメソッドでも、同じファイルが Ruby として動きます。
書けることの一覧は [doc/language.md](doc/language.md)、CPU や環境を足す方法は [doc/porting.md](doc/porting.md) (どちらも英語) にあります。

## 状態

試験的な段階です。C のインターフェースも言語も変わることがあります。

## 向くこと・向かないこと

整数・32 ビットの小数・それらの配列をループで計算するメソッドに向きます (FFT、レイキャスト、粒子、フィルタなど)。

次のものは速くなりません。

- 短いメソッド。Ruby からの呼び出しに VM と同じくらいの時間がかかるため、数個の計算だけでは変わらないか、遅くなります。
- 時間の多くが描画・入出力・文字列・ハッシュ・ブロック・オブジェクトの生成にあるプログラム。
- すぐに起動する必要があるプログラム。起動のたびにコンパイルの時間がかかります。

## 要るもの

- ESP32-P4 か ESP32-S3
- `MRB_NO_BOXING` と `MRB_INT64` を付けた mruby (PicoRuby の mruby の VM)。mruby/c では動きません
- PSRAM。機械語は VM のメモリに置くので、VM のメモリが PSRAM にあること
- コンパイル中のメモリ。ソースの大きさの約 14 倍、メソッドが多いとそれ以上。終わると返します
- フラッシュ 103 KB (P4)・94 KB (S3)。Prism は含みません

## mrbgem として使う

PicoRuby の build_config に書きます。`mruby-compiler` をこの gem より先に書いてください。
無いときは、PC で作った機械語を読み込む部分だけが入ります。

```ruby
conf.cc.defines << 'MRB_NO_BOXING' << 'MRB_INT64'
conf.picoruby
conf.gem core: 'mruby-compiler'
conf.gem github: 'family-mruby/mruby-pico-aot'
```

組み込んだだけでは何も起きません。プログラムから `paot_make` と `paot_load_made` を呼びます。
呼び方は [examples/esp32/main/main.c](examples/esp32/main/main.c) にあります。

## 測った値

ESP32-P4 は 400 MHz、ESP32-S3 は 240 MHz。VM と機械語は PSRAM。1 回の呼び出しの時間です。

| メソッド | CPU | mruby | 機械語 |
|---|---|---|---|
| FFT (Q15、512 点) | P4 | 142.9 ms | 1.20 ms (gcc の C は 1.17 ms) |
| | S3 | 124 ms | 3.75〜4.15 ms |
| レイキャスト (float32) | P4 | 14.1 ms | 0.11 ms |
| 粒子 | P4 | 6.6 ms | 0.35 ms |
| 16 要素の合計 | P4 | 253 us | 8.9 us |
| 制御の 1 回分 (角度の合成と PID、float32) | S3 | 30〜32 us | 11.6〜16 us |
| 空のメソッド | S3 | 3.5〜7.3 us | 3.8〜4.1 us |

既存のゲームの 1 フレーム全体を、同じプログラムで mruby と機械語とで比べると、P4 の 3 本で 1.8・1.2〜1.3・1.2 倍、S3 の 1 本で 1.8 倍です。
描画と、印の無い Ruby の時間は変わらないため、メソッド単体の差よりずっと小さくなります。
印を付けるために一部を書き換えており、その書き換えだけで 1.0〜2.0 倍速くなった分は、この値に含めていません。

起動のたびに、P4 では 6 メソッドで 40〜77 ms、41 KB のソースで 159 ms、259 メソッド・64 KB のソースで 1,130 ms かかります。
S3 では 153〜218 ms でした。コンパイル中のメモリは、41 KB で 543 KB、64 KB で 1,530 KB です。

## 試験

gcc と CRuby があれば PC で動きます。

```sh
git clone --depth 1 --branch v2.1.0 https://github.com/ruby/prism vendor/prism
ruby test/run.rb
```

## ライセンス

MIT
