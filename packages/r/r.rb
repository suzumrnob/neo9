# R: 統計とグラフの R を、Ruby の部品のように使う
#   R.mean([1, 2, 3])                  R の関数を、そのままの名前で
#   R.call("t.test", a, b)             名前に点があるとき
#   R.plot(x, y, main: "題", col: "red")   グラフは窓に出る
#   R.eval("1 + 1")                    R の式をそのまま
require "fiddle/import"

module R
  class Error < StandardError; end

  module Lib
    extend Fiddle::Importer
    def self.open
      return if @ready
      dlload "rlib"
      ["fn r_open() -> i32", "fn r_begin(f: const u8[:])", "fn r_name(s: const u8[:])", "fn r_str(s: const u8[:])", "fn r_raw(s: const u8[:])",
       "fn r_num(v: f64)", "fn r_vec(v: const f64[:])", "fn r_send() -> i32", "fn r_eval(s: const u8[:]) -> i32",
       "fn r_len() -> i32", "fn r_copy(out: u8[:])", "fn r_count() -> i32", "fn r_nums(out: f64[:])",
       "fn r3_begin(title: const u8[:])", "fn r3_labels(x: const u8[:], y: const u8[:], z: const u8[:])",
       "fn r3_points(x: const f64[:], y: const f64[:], z: const f64[:], color: i32) -> i32",
       "fn r3_surface(x: const f64[:], y: const f64[:], z: const f64[:]) -> i32",
       "fn r3_matrix(code: const u8[:]) -> i32", "fn r3_fit(how: const u8[:]) -> i32", "fn r3_show() -> i32"].each { |x| extern x }
      @ready = true
    end

    def self.start
      open
      raise Error, "R を始められませんでした" if r_open < 0
    end

    def self.put(a)
      case a
      when Numeric then r_num(a.to_f)
      when true then r_raw("TRUE")
      when false then r_raw("FALSE")
      when nil then r_raw("NULL")
      when Array
        if a.all? { |x| x.is_a?(Numeric) } then r_vec(a.map { |x| x.to_f })
        else r_raw("c(" + a.map { |x| x.to_s.inspect }.join(",") + ")")
        end
      else r_str(a.to_s)
      end
    end

    def self.text
      n = r_len
      return "" if n == 0
      s = "\0" * n
      r_copy(s)
      s
    end

    def self.answer(kind)
      case kind
      when 0 then raise Error, "R が終わっていました"
      when 33 then raise Error, text
      when 110 then nil
      when 115 then text
      else
        v = [0.0] * r_count
        r_nums(v) if v.size > 0
        v.size == 1 ? v[0] : v
      end
    end
  end

  def self.call(name, *args, **opts)
    Lib.start
    opts = { xlab: "x", ylab: "y" }.merge(opts) if name.to_s == "plot"
    Lib.r_begin(name.to_s)
    args.each { |a| Lib.put(a) }
    opts.each { |k, v| Lib.r_name(k.to_s); Lib.put(v) }
    Lib.answer(Lib.r_send)
  end

  # 3 次元のグラフ。窓を引っぱると回る。点と面は重ねられる
  #   R.plot3d("題", xlab: "幅") { |g| g.points(x, y, z); g.fit }
  #   R.plot3d("波") { |g| g.surface(-3..3, -3..3) { |x, y| Math.sin(x) * Math.cos(y) } }
  #   R.plot3d("火山") { |g| g.matrix("volcano") }
  class Plot3D
    def points(x, y, z, color = -1)
      bad if Lib.r3_points(f(x), f(y), f(z), color) < 0
    end

    # x と y は数の並びか範囲。z は並び (x が先に進む順) か、ブロックで
    def surface(x, y, z = nil)
      x = spread(x)
      y = spread(y)
      z = y.map { |b| x.map { |a| yield(a, b).to_f } }.flatten unless z
      bad if Lib.r3_surface(x, y, f(z.flatten)) < 0
    end

    def matrix(code)
      Lib.start
      Lib.answer(Lib.r3_matrix(code))
      nil
    end

    # 直前の点に合う面。"lm" は平らな面、"loess" はなめらかな面。答えはあてはまりの良さ (1 が最高)
    def fit(how = "lm")
      Lib.start
      Lib.answer(Lib.r3_fit(how))[0]
    end

    private

    def f(v)
      v.map { |a| a.to_f }
    end

    def spread(v)
      return f(v) unless v.is_a?(Range)
      a = v.first.to_f
      w = v.last - a
      (0..48).map { |i| a + w * i / 48 }
    end

    def bad
      raise Error, "3 次元のグラフ: 点は x y z の数を同じに、面は z の数を x の数 × y の数にしてください"
    end
  end

  def self.plot3d(title = "", xlab: "x", ylab: "y", zlab: "z")
    Lib.open
    Lib.r3_begin(title)
    Lib.r3_labels(xlab, ylab, zlab)
    yield Plot3D.new
    raise Error, "3 次元のグラフの窓を開けませんでした" if Lib.r3_show < 0
  end

  def self.eval(code)
    Lib.start
    Lib.answer(Lib.r_eval(code))
  end

  def self.method_missing(name, *args, **opts)
    call(name, *args, **opts)
  end
end
