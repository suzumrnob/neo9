# Fiddle::Importer: C、Goose、BASIC09、Modula-2 で作った部品のモジュールを、Ruby から呼ぶ
#   module Calc
#     extend Fiddle::Importer
#     dlload "calc"                              # /h0/CMDS か、今いる場所のモジュール
#     extern "int add(int, int)"                 # C の書き方 (Ruby の標準の Fiddle と同じ)
#     extern "fn mean(v: const f64[:]) -> f64"   # Goose の書き方 (Goose の extern の中と同じ)
#   end
#   Calc.add(1, 2)
# neo9 で足したもの: Goose の書き方、"basic09:" と "modula2:" の印 (Goose と同じ)、配列をそのまま渡せること
module Fiddle
  class Error < StandardError; end
  class DLError < Error; end

  NULL = nil
  # 型の名前 => [F$Call の文字, バイト数, pack の文字, 符号なしか]
  TYPES = {
    "i8" => ["i", 1, "c"], "u8" => ["i", 1, "C", 8], "bool" => ["i", 1, "C"],
    "i16" => ["i", 2, "s"], "u16" => ["i", 2, "S", 16],
    "i32" => ["i", 4, "l"], "u32" => ["i", 4, "L", 32],
    "i64" => ["l", 8, "q"], "u64" => ["l", 8, "Q"],
    "f32" => ["f", 4, "e"], "f64" => ["d", 8, "E"],
    "ptr" => ["i", 4, "L", 32],
  }
  C_TYPES = {
    "char" => "i8", "signed char" => "i8", "unsigned char" => "u8", "bool" => "bool", "_Bool" => "bool",
    "short" => "i16", "unsigned short" => "u16", "int" => "i32", "signed" => "i32", "unsigned" => "u32", "unsigned int" => "u32",
    "long" => "i32", "unsigned long" => "u32", "long long" => "i64", "unsigned long long" => "u64",
    "int8_t" => "i8", "uint8_t" => "u8", "int16_t" => "i16", "uint16_t" => "u16", "int32_t" => "i32", "uint32_t" => "u32",
    "int64_t" => "i64", "uint64_t" => "u64", "size_t" => "u32", "ssize_t" => "i32", "intptr_t" => "i32", "uintptr_t" => "u32",
    "float" => "f32", "double" => "f64",
  }

  # メモリーの場所
  class Pointer
    attr_reader :size

    def self.malloc(size, free = nil) new(Neo9.malloc(size), size) end
    def self.[](value) value.is_a?(Pointer) ? value : new(value.to_i) end

    def initialize(address, size = 0)
      @address = address
      @size = size
    end

    def to_i() @address end
    def null?() @address == 0 end
    def +(n) Pointer.new(@address + n, @size > n ? @size - n : 0) end
    def -(n) self + -n end
    def ==(o) o.is_a?(Pointer) && to_i == o.to_i end
    def [](at, n = nil) n ? Neo9.peek(@address + at, n) : Neo9.peek(@address + at, 1).getbyte(0) end

    def []=(at, n, value = nil)
      value ? Neo9.poke(@address + at, value.byteslice(0, n)) : Neo9.poke(@address + at, [n].pack("C"))
    end

    # n を省くと、C の文字列 (0 で終わる) として読む
    def to_s(n = nil) null? ? "" : Neo9.peek(@address, n || -1) end
    def to_str(n = nil) Neo9.peek(@address, n || @size) end
    def free() Neo9.free(@address); @address = 0 end
    def inspect() "#<Fiddle::Pointer 0x#{@address.to_s(16)}>" end
  end

  # つないだ部品
  class Handle
    attr_reader :name, :lang, :sigs

    def initialize(name)
      @lang = name.start_with?("basic09:") ? :basic09 : name.start_with?("modula2:") ? :modula2 : :c
      @file = @lang == :c ? name : name[8..-1]
      @name = @file.split("/")[-1].to_s
      @mod = Neo9.link(@file)
      not_linked(-@mod) if @mod < 0
      @sigs = {}
      Neo9.exports(@mod).each_slice(2) { |k, v| @sigs[k] = v }
      lend
      start
    end

    def not_linked(e)
      raise DLError, "ERROR ##{e}: 部品 #{@file} をつなげません" unless [216, 221, 249].include?(e)
      raise DLError, "#{@file} は部品ではなく、main のあるプログラムです" if e == 249
      raise DLError, "部品 #{@file} がありません"
    end

    # 部品は標準の関数を持たず、mruby から借りる。貸せないものがあれば、動かす前に知らせる
    def lend
      @@mine ||= Neo9.exports(Neo9.module_id).each_slice(2).map { |k, v| k } + ["stdin", "stdout", "stderr"]
      no = Neo9.lent(@mod).uniq.reject { |n| @@mine.include?(n) || @sigs.key?(n) || Math.respond_to?(n) || Neo9.global?(n) }
      raise DLError, "部品 #{@file} が使う関数を、mruby は持っていません: #{no.take(6).join(", ")}" unless no.empty?
    end

    def start
      if @sigs.key?("goose_init")
        @lang = :goose
        Neo9.call(Neo9.entry(@mod, "goose_init"), "vii", [0, 0])
      elsif @lang == :modula2 && @sigs.key?("#{@name}__init")
        Neo9.call(Neo9.entry(@mod, "#{@name}__init"), @sigs["#{@name}__init"], [])
      end
    end

    def symbol(name)
      name = "#{@name}_#{name}" if @lang == :modula2
      name = name.downcase if @lang == :basic09 && !@sigs.key?(name)
      name
    end

    # 外から呼べる関数 (しるしのものは除く)
    def functions
      @sigs.keys.reject { |k| k.start_with?("_") || k.start_with?("goose_") || k.include?("__") }.map { |k| @lang == :modula2 && k.start_with?(@name + "_") ? k[@name.size + 1..-1] : k }
    end

    def sym?(name) @sigs.key?(symbol(name)) end
    def entry(name) Neo9.entry(@mod, symbol(name)) end
    def sig(name) @sigs[symbol(name)] end
  end

  # 宣言 1 つ: 名前、引数 [形, 型]、答え [形, 型]。形は :value :ref (i32&) :slice (f64[:]) :ptr (C の *)
  class Signature
    attr_reader :name, :args, :ret, :text

    def initialize(text)
      @text = text.strip.chomp(";")
      @text.start_with?("fn ") ? goose(@text[3..-1]) : c(@text)
    end

    def bad(why) raise DLError, "宣言を読めません: #{@text}\n  #{why}" end

    def split(s) s.strip.empty? ? [] : s.split(",").map { |x| x.strip } end

    def cut(s)
      a = s.index("(")
      b = s.rindex(")")
      bad 'かっこがありません。例: "int add(int, int)"  "fn add(a: i32, b: i32) -> i32"' unless a && b && a < b
      [s[0...a].strip, s[a + 1...b], s[b + 1..-1].strip]
    end

    def goose(s)
      @name, list, rest = cut(s)
      @args = split(list).map { |x| goose_type(x.include?(":") ? x[x.index(":") + 1..-1] : bad("引数は「名前: 型」と書きます。例: a: i32")) }
      rest, @cname = rest.split("=", 2) if rest.include?("=")
      rest = rest.to_s.strip
      bad "答えの型は -> のあとに書きます。例: -> f64" unless rest.empty? || rest.start_with?("->")
      @ret = rest.empty? ? nil : goose_type(rest[2..-1])
    end

    def goose_type(t)
      t = t.strip
      t = t[6..-1].strip if t.start_with?("const ")
      form = :value
      if t.end_with?("[:]") then form, t = :slice, t[0..-4]
      elsif t.end_with?("&") then form, t = :ref, t[0..-2]
      end
      t = t.strip
      bad "型 #{t} は使えません。使えるのは i8 u8 i16 u16 i32 u32 i64 u64 f32 f64 bool と、\n  それに & か [:] を付けたものです" if !TYPES.key?(t) || t == "ptr"
      [form, t]
    end

    def c(s)
      head, list, rest = cut(s)
      star = head.count("*")
      words = head.gsub("*", " ").split
      @name = words.pop
      @args = split(list).reject { |x| x == "void" }.map { |x| c_type(x) }
      @ret = words == ["string"] ? [:string, "i8"] : star > 0 ? [:ptr, "char"] : words == ["void"] ? nil : c_type(words.join(" "))
      bad "答えの型がありません。例: int add(int, int)" if words.empty?
    end

    def c_type(x)
      ptr = x.include?("*") || x.include?("[")
      x = x[0...x.index("[")] if x.include?("[")
      w = x.gsub("*", " ").split - ["const", "volatile", "struct", "restrict"]
      t = C_TYPES[w.join(" ")]
      t ||= C_TYPES[w[0..-2].join(" ")] if w.size > 1      # 名前が付いているとき
      return [:ptr, t || "u8"] if ptr
      bad "型 #{x} は使えません" unless t
      [:value, t]
    end

    def symbol() @cname ? @cname.delete('"').strip : @name end

    # F$Call の型
    def wasm(lang)
      s = @ret ? (@ret[0] == :value ? TYPES[@ret[1]][0] : "i") : (lang == :basic09 || lang == :modula2 ? "i" : "v")
      @args.each do |form, t|
        s += lang == :basic09 ? "ii" : form == :value ? TYPES[t][0] : form == :slice && lang != :goose ? "ii" : "i"
      end
      s += "i" if @ret && @ret[0] == :slice
      s
    end
  end

  class Function
    KIND = { "i" => "整数かポインター", "l" => "64 ビットの整数", "f" => "float (f32)", "d" => "double (f64)", "v" => "なし" }

    attr_reader :name

    def initialize(handle, sig)
      @h = handle
      @s = sig
      @name = sig.name
      sym = sig.symbol
      unless handle.sym?(sym)
        l = handle.functions
        raise DLError, "部品 #{handle.name} に #{sym} はありません\n  あるもの: #{l.empty? ? "(なし)" : l.take(12).join(", ")}"
      end
      if sig.ret && (handle.lang == :basic09 || (sig.ret[0] == :slice && handle.lang != :goose))
        raise DLError, handle.lang == :basic09 ? "BASIC09 の手続きは値を返せません: #{sig.text}\n  答えは r: f64& のように受け取ります" : "[:] を返せるのは、Goose の部品だけです: #{sig.text}"
      end
      @wasm = sig.wasm(handle.lang)
      check(handle.sig(sym), sig.text)
      @func = handle.entry(sym)
      @quick = quick_kinds
      @plain = sig.ret.nil? || (sig.ret[0] == :value && ["i32", "i64", "f32", "f64"].include?(sig.ret[1]))
    end

    QUICK = { "i32" => "i", "u32" => "u", "i64" => "l", "f32" => "f", "f64" => "d" }

    def quick_kinds
      return nil if @h.lang == :basic09 || @wasm.size != @s.args.size + 1 || (@s.ret && @s.ret[0] == :slice)
      k = @s.args.map { |form, t| form == :value ? QUICK[t] : form == :ptr && t == "i8" ? "s" : nil }
      k.include?(nil) ? nil : k.join
    end

    # 宣言と、部品の中の本当の型をくらべる
    def check(real, text)
      return if real == @wasm
      a, b = real[1..-1], @wasm[1..-1]
      why = if a.size != b.size
        "引数の数がちがいます。宣言は #{b.size} 個、部品は #{a.size} 個です" + (@h.lang == :c ? "\n  ([:] は、場所と個数の 2 個に数えます)" : "")
      elsif a != b
        i = (0...a.size).find { |j| a[j] != b[j] }
        "#{i + 1} 番目の引数は、宣言では #{KIND[b[i]]}、部品では #{KIND[a[i]]} です"
      else
        "答えは、宣言では #{KIND[@wasm[0]]}、部品では #{KIND[real[0]]} です"
      end
      raise DLError, "宣言が部品と合っていません: #{text}\n  #{why}"
    end

    def call(*args)
      unless args.size == @s.args.size
        raise ArgumentError, "#{@name} の引数は #{@s.args.size} 個です (#{args.size} 個渡しました)\n  #{@s.text}"
      end
      if @quick
        r = Neo9.quick(@func, @wasm, @quick, args)
        return @plain ? r : result(r) unless r == false
      end
      list = []
      back = []        # 呼んだあとで、配列に書き戻すもの [配列, 中身, pack の書き方]
      keep = []
      @s.args.each_with_index { |(form, t), i| pass(form, t, args[i], i, list, back, keep) }
      if @s.ret && @s.ret[0] == :slice
        len = "\0" * 8
        list << len
        at = Neo9.call(@func, @wasm, list)
        n = len.unpack1("q")
        size = TYPES[@s.ret[1]][1]
        r = n > 0 ? Neo9.peek(at, n * size) : ""
        r = r.unpack(TYPES[@s.ret[1]][2] + "*") unless @s.ret[1] == "u8"
      else
        r = result(Neo9.call(@func, @wasm, list))
      end
      back.each { |to, bytes, pack| to.is_a?(String) ? to.replace(basic_text(bytes)) : to.replace(bools(bytes.unpack(pack), pack)) }
      r
    end

    # BASIC09 の STRING は、255 の文字か、入れ物の終わりまで
    def basic_text(s)
      n = (0...s.bytesize).find { |i| s.getbyte(i) == 255 }
      n ? s.byteslice(0, n) : s
    end

    def bools(a, pack) pack == "C*?" ? a.map { |x| x != 0 } : a end

    def result(v)
      return nil unless @s.ret
      form, t = @s.ret
      return v == 0 ? nil : Neo9.peek(v & 0xffffffff, -1) if form == :string
      return Pointer.new(v & 0xffffffff) if form == :ptr
      return v != 0 if t == "bool"
      return v & (1 << TYPES[t][3]) - 1 if TYPES[t][3]
      v
    end

    def wrong(i, want, v)
      raise TypeError, "#{@name} の #{i + 1} 番目の引数は#{want}です (#{v.class} を渡しました)\n  #{@s.text}"
    end

    def scalar(t, v, i)
      return v ? 1 : 0 if t == "bool" && (v == true || v == false)
      if TYPES[t][0] == "i" || TYPES[t][0] == "l"
        v = v.ord if t == "u8" && v.is_a?(String) && v.size == 1
        wrong(i, "整数", v) unless v.is_a?(Integer)
        bits = TYPES[t][1] * 8
        if t != "ptr" && (v >= 1 << bits || v < -(1 << bits - 1))
          raise RangeError, "#{@name} の #{i + 1} 番目の引数 #{v} は、#{t} に入りません\n  #{@s.text}"
        end
        v
      else
        wrong(i, "数", v) unless v.is_a?(Integer) || v.is_a?(Float)
        v.to_f
      end
    end

    # 値を、メモリーに置ける形にする: [バイト列, 個数]
    def bytes(form, t, v, i, back)
      if v.is_a?(String)
        if @h.lang == :basic09 && !v.frozen?
          b = v + ""
          back << [v, b, nil]
          return [b, b.bytesize]
        end
        return [v, v.bytesize / TYPES[t][1]]
      end
      wrong(i, form == :ref ? "、入れ物の配列 (例 [0])" : "配列か文字列", v) unless v.is_a?(Array)
      pack = TYPES[t][2] + "*"
      b = v.map { |x| scalar(t, x, i) }.pack(pack)
      back << [v, b, pack] unless v.frozen?
      [b, v.size]
    end

    def pass(form, t, v, i, list, back, keep)
      basic = @h.lang == :basic09
      if form == :value
        x = scalar(t, v, i)
        return list << x unless basic
        b = [x].pack(TYPES[t][2])
        return list << b << b.bytesize
      end
      v = v.to_ptr if v.is_a?(Struct)
      if v.nil? || v.is_a?(Pointer) || v.is_a?(Integer)
        wrong(i, form == :ref ? "、入れ物の配列 (例 [0])" : "配列か文字列", v) unless form == :ptr && !basic
        return list << v.to_i
      end
      b, n = bytes(form, t, v, i, back)
      if form == :ref && n != 1 && !v.is_a?(String)
        raise ArgumentError, "#{@name} の #{i + 1} 番目の引数は、1 個入りの配列です (例 [0])\n  #{@s.text}"
      end
      if basic then list << b << b.bytesize
      elsif form != :slice then list << b
      elsif @h.lang == :goose
        s = [Neo9.address(b), n].pack("Lq")
        keep << b
        list << s
      else
        raise ArgumentError, "Modula-2 の部品に、空の配列は渡せません" if @h.lang == :modula2 && n == 0
        list << b << (@h.lang == :modula2 ? n - 1 : n)
      end
    end

    def to_proc() f = self; ->(*a) { f.call(*a) } end
    def inspect() "#<Fiddle::Function #{@s.text}>" end
  end

  # C の構造体:  Rect = struct ["int x", "int y", "char name[8]"];  r = Rect.malloc;  r.x = 5
  class Struct
    def self.layout(list)
      at = 0
      most = 1
      @fields = {}
      list.each do |text|
        text = text.strip.chomp(";")
        n = text.include?("[") ? text[text.index("[") + 1..-1].to_i : nil
        text = text[0...text.index("[")] if n
        words = text.gsub("*", " * ").split
        name = words.pop
        type = words.include?("*") ? "ptr" : C_TYPES[(words - ["const"]).join(" ")]
        raise DLError, "構造体の型を読めません: #{text}" unless type
        size = TYPES[type][1]
        at = (at + size - 1) / size * size
        most = size if size > most
        @fields[name] = [at, type, n]
        at += size * (n || 1)
        define_method(name) { self[name] }
        define_method(name + "=") { |v| self[name] = v }
      end
      @size = (at + most - 1) / most * most
      self
    end

    def self.size() @size end
    def self.fields() @fields end
    def self.malloc(free = nil) new(Pointer.malloc(@size)) end

    attr_reader :to_ptr

    def initialize(at) @to_ptr = at.is_a?(Pointer) ? at : Pointer.new(at.to_i) end
    def to_i() @to_ptr.to_i end

    def field(name) self.class.fields[name.to_s] || raise(ArgumentError, "構造体に #{name} はありません。あるもの: #{self.class.fields.keys.join(", ")}") end

    def [](name)
      at, type, n = field(name)
      _, size, pack = TYPES[type]
      s = Neo9.peek(to_i + at, size * (n || 1))
      return s.unpack1(pack) unless n
      return s unless type == "i8"
      e = (0...s.bytesize).find { |i| s.getbyte(i) == 0 }
      e ? s.byteslice(0, e) : s
    end

    def []=(name, v)
      at, type, n = field(name)
      s = v.is_a?(String) ? (v + "\0").byteslice(0, n || 1) : (n ? v : [v.respond_to?(:to_ptr) ? v.to_ptr.to_i : v.is_a?(Pointer) ? v.to_i : v]).pack(TYPES[type][2] + "*")
      Neo9.poke(to_i + at, s)
    end
  end

  module Importer
    def struct(list) Class.new(Struct).layout(list) end

    def dlload(*names)
      @fiddle_handles = names.flatten.map { |n| n.is_a?(Handle) ? n : Handle.new(n) }
    end

    def extern(text, *opts)
      sig = Signature.new(text)
      raise DLError, "先に dlload \"部品の名前\" と書いてください" if !@fiddle_handles || @fiddle_handles.empty?
      h = @fiddle_handles.find { |x| x.sym?(sig.symbol) } || @fiddle_handles[-1]
      f = Function.new(h, sig)
      define_singleton_method(sig.name) { |*a| f.call(*a) }
      f
    end
  end

  def self.dlopen(name) Handle.new(name) end
  def self.malloc(n) Neo9.malloc(n) end
  def self.free(p) Neo9.free(p.to_i) end
end
