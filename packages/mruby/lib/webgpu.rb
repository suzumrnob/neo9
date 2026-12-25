# WebGPU: GPU で描き、GPU で計算する。書き方はブラウザーの WebGPU と同じで、名前を Ruby 風にする
#   device.createBuffer({size: 64, usage: ...})  →  device.create_buffer(size: 64, usage: ...)
#   説明: https://developer.mozilla.org/ja/docs/Web/API/WebGPU_API
# neo9 で足したもの: WebGPU.device、WebGPU.window、WebGPU.loop、read_buffer
require "gfx"
require "neo9/api/webgpu"

module WebGPU
  T = Neo9::WebGPUTable
  WHOLE = 0xffffffffffffffff

  def self.table(name)
    (@tables ||= {})[name] ||= begin
      h = {}
      T.const_get(name).each_line { |l| k, rest = l.chomp.split(" ", 2); h[k] = rest.to_s }
      h
    end
  end

  # BufferUsage::VERTEX など
  %w[BufferUsage TextureUsage ShaderStage ColorWriteMask MapMode].each do |name|
    m = Module.new
    table("FLAGS")[name].to_s.split(" ").each { |x| k, v = x.split("="); m.const_set(k, v.to_i) }
    const_set(name, m)
  end

  def self.handle() @handle ||= Fiddle::Handle.new("wgpu") end

  # モジュールの関数を呼ぶ
  def self.c(name, *args)
    @entries ||= {}
    e = @entries[name] ||= [handle.entry(name), handle.sig(name)]
    Neo9.call(e[0], e[1], args)
  end

  def self.camel(name)
    a = name.to_s.split("_")
    a[0] + a[1..-1].map { |x| x[0].upcase + x[1..-1] }.join
  end

  # ----- 構造体 -----
  # [大きさ, { 項目 => [場所, 種類, 1 つ前の項目] }, 初めのバイト列]
  def self.layout(name)
    (@layouts ||= {})[name] ||= begin
      line = table("STRUCTS")[name] or raise ArgumentError, "WebGPU に構造体 #{name} はありません"
      size, *list = line.split(" ")
      fields = {}
      before = nil
      list.each do |x|
        n, at, kind = x.split(":")
        fields[n] = [at.to_i, kind, before]
        before = n
      end
      first = "\0" * size.to_i
      fields.each_value { |at, kind, _| put(first, at, layout(kind[1..-1])[2]) if kind[0] == "@" }
      table("INITS")[name].to_s.split(" ").each { |x| n, v = x.split("="); put(first, fields[n][0], number(fields[n][1], v.to_i)) }
      [size.to_i, fields, first]
    end
  end

  def self.put(s, at, bytes) Neo9.poke(Neo9.address(s) + at, bytes) end

  def self.number(kind, v)
    case kind[0]
    when "b" then [v == true || v == 1 ? 1 : 0].pack("L")
    when "=" then [v].pack("L")
    when "|" then [v].pack("Q")
    when "Q" then [v & 0xffffffff, v >> 32 & 0xffffffff].pack("L2")
    else [v].pack(kind)
    end
  end

  def self.enum(name, v)
    return v if v.is_a?(Integer)
    list = table("ENUMS")[name].split(" ")
    want = v.to_s.tr("_", "-") + "="
    hit = list.find { |x| x.start_with?(want) }
    raise ArgumentError, "WebGPU の #{name} に #{v.inspect} はありません\n  あるもの: #{list.map { |x| x.split("=")[0] }.take(16).join(", ")}" unless hit
    hit.split("=")[1].to_i
  end

  # 値 1 つを、メモリーに置く形にする
  def self.bytes(kind, v, keep, where)
    case kind[0]
    when "o"
      raise TypeError, "WebGPU の #{where} には、WebGPU で作ったものを渡します (#{v.class} を渡しました)" unless v.nil? || v.is_a?(Item)
      [v ? v.id : 0].pack("L")
    when "=" then [enum(kind[1..-1], v)].pack("L")
    when "s"
      return [0, 0].pack("L2") if v.nil?
      keep << v
      [Neo9.address(v), v.bytesize].pack("L2")
    when "@" then struct(kind[1..-1], v, keep)
    when "*" then [pointer(kind[1..-1], v, keep, where)[0]].pack("L")
    else number(kind, v)
    end
  end

  # 指す先を作る: [番地, 個数]
  def self.pointer(type, v, keep, where)
    return [0, 0] if v.nil?
    if v.is_a?(String) then s, n = v, v.bytesize
    elsif table("STRUCTS").key?(type)
      many = v.is_a?(Array) && (v.empty? || v[0].is_a?(Hash) || v[0].nil?)
      list = many ? v : [v]
      s, n = list.map { |x| x ? struct(type, x, keep) : layout(type)[2] }.join, list.size
    elsif table("ENUMS").key?(type) then s, n = v.map { |x| enum(type, x) }.pack("L*"), v.size
    elsif type == "uint32_t" then s, n = v.pack("L*"), v.size
    elsif type == "void" then s = v.pack(v.any? { |x| x.is_a?(Float) } ? "e*" : "l*"); n = s.bytesize
    else
      v = [v] unless v.is_a?(Array)
      s, n = v.map { |x| bytes("o", x, keep, where) }.join, v.size
    end
    keep << s
    [s.empty? ? 0 : Neo9.address(s), n]
  end

  def self.struct(name, v, keep)
    size, fields, first = layout(name)
    s = first.dup
    v = fields.keys.reject { |k| k == "nextInChain" }.zip(v).to_h.reject { |_, x| x.nil? } if v.is_a?(Array)   # 色 [r, g, b, a] や大きさ [w, h]
    raise TypeError, "WebGPU の #{name} は、{ 名前: 値 } の形で書きます (#{v.class} を渡しました)" unless v.is_a?(Hash)
    v.each do |key, x|
      key = camel(key)
      if key == "resource" && !fields.key?(key)      # ブラウザーと同じ書き方の resource: も読む
        v2 = x.is_a?(Hash) ? x : x.kind == "Sampler" ? { sampler: x } : { texture_view: x }
        v2.each { |k2, x2| f = fields[camel(k2)]; put(s, f[0], bytes(f[1], x2, keep, k2)) }
        next
      end
      next if key == "layout" && x.to_s == "auto"
      at, kind, before = fields[key]
      unless at
        names = fields.keys.reject { |k| k == "nextInChain" || k.end_with?("Count") }
        raise ArgumentError, "WebGPU の #{name} に #{key} はありません\n  あるもの: #{names.join(", ")}"
      end
      if kind[0] == "*" && before && before.end_with?("Count")
        p, n = pointer(kind[1..-1], x, keep, key)
        put(s, fields[before][0], [n].pack("L"))
        put(s, at, [p].pack("L"))
      else
        put(s, at, bytes(kind, x, keep, key))
      end
    end
    s
  end

  # ----- 作ったもの ----- device、buffer、pass など。メソッドは webgpu.h の関数の表から見つける
  DEFAULTS = { "instanceCount" => 1, "workgroupCountY" => 1, "workgroupCountZ" => 1, "size" => WHOLE }

  class Item
    attr_reader :id, :kind

    def initialize(kind, id)
      @kind = kind
      @id = id
    end

    def queue() @queue ||= Item.new("Queue", WebGPU.c("wgpuDeviceGetQueue", @id)) end

    def create_shader_module(code:, label: nil)
      keep = []
      source = WebGPU.struct("ShaderSourceWGSL", { code: code }, keep)
      WebGPU.put(source, 4, [2].pack("L"))
      keep << source
      d = WebGPU.struct("ShaderModuleDescriptor", { label: label }, keep)
      WebGPU.put(d, 0, [Neo9.address(source)].pack("L"))
      WebGPU.made("ShaderModule", WebGPU.c("wgpuDeviceCreateShaderModule", @id, d))
    end

    # バッファーの中身を CPU に読み戻す。COPY_SRC の印が要る
    def read_buffer(buffer, size, at = 0)
      s = "\0" * size
      raise "WebGPU: バッファーを読み戻せません (usage に COPY_SRC がありますか)" if WebGPU.c("neo9_read", WebGPU.instance, @id, buffer.id, at, size, s) == 0
      s
    end

    def release() WebGPU.c("wgpu#{@kind}Release", @id) end
    def inspect() "#<WebGPU::#{@kind}>" end
    def respond_to_missing?(name, all = false) !!line(name) end

    def line(name)
      n = WebGPU.camel(name)
      WebGPU.table("FUNCS")[@kind + n[0].upcase + n[1..-1]]
    end

    def method_missing(name, *args, **desc)
      args << desc unless desc.empty?
      l = line(name)
      raise NoMethodError, "WebGPU の #{@kind} に #{name} はありません" unless l
      ret, _, *params = l.split(" ")
      raise NotImplementedError, "WebGPU の #{name} は、Ruby からは使えません" if l.include?(":?")
      keep = []
      out = [@id]
      until params.empty?
        pname, kind = params.shift.split(":")
        nname, nkind = params[0].to_s.split(":")
        if pname.end_with?("Count") && nkind.to_s[0] == "*"        # 個数と並び
          params.shift
          p, n = WebGPU.pointer(nkind[1..-1], args.shift, keep, nname)
          out << n << p
        elsif kind == "*void" && nname.to_s.downcase.end_with?("size")    # データと大きさ
          params.shift
          p, n = WebGPU.pointer("void", args.shift, keep, pname)
          out << p << n
        elsif args.empty?
          out << (kind == "s" ? "\0" * 8 : DEFAULTS[pname] == WHOLE ? -1 : DEFAULTS[pname] || 0)
        else
          v = args.shift
          case kind[0]
          when "*" then out << WebGPU.pointer(kind[1..-1], v, keep, pname)[0]
          when "o" then out << (v ? v.id : 0)
          when "=" then out << WebGPU.enum(kind[1..-1], v)
          when "s" then out << WebGPU.bytes("s", v, keep, pname)
          when "b" then out << (v ? 1 : 0)
          else out << v
          end
        end
      end
      raise ArgumentError, "WebGPU の #{name} に渡すものが多すぎます\n  引数: #{l.split(" ")[2..-1].map { |x| x.split(":")[0] }.join(", ")}" unless args.empty?
      n = WebGPU.camel(name)
      r = WebGPU.c("wgpu#{@kind}#{n[0].upcase}#{n[1..-1]}", *out)
      ret[0] == "o" ? WebGPU.made(ret[1..-1], r & 0xffffffff) : ret == "v" ? nil : r
    end
  end

  def self.made(kind, id)
    raise "WebGPU: #{kind} を作れません" if id == 0
    x = Item.new(kind, id)
    @frame << x if @frame
    x
  end

  # ----- 始め方 -----
  def self.instance() @instance ||= c("wgpuCreateInstance", 0) end

  def self.adapter
    @adapter ||= begin
      a = c("neo9_adapter", instance)
      raise "このブラウザーでは WebGPU が使えません\n  新しい Chrome か Edge で開いてください" if a == 0
      a
    end
  end

  def self.device
    @device ||= begin
      d = c("neo9_device", adapter)
      raise "WebGPU: GPU の用意ができません" if d == 0
      check
      Item.new("Device", d)
    end
  end

  # GPU から届いたまちがいがあれば、説明して止まる
  def self.check
    s = "\0" * 2048
    n = c("neo9_error", s, 2048)
    return if n == 0
    s = s.byteslice(0, n).split("\n[Invalid")[0]           # 2 つ目からは、1 つ目につられて出たもの
    where, why = s.split(" error: ", 2)
    if why
      line, column = where.split(":").last(2)
      raise "WebGPU: シェーダーの #{line} 行目、#{column} 文字目にまちがいがあります\n  " + why.split("\n\n")[0].gsub("\n", "\n  ")
    end
    raise "WebGPU: 使い方にまちがいがあります\n  " + s.strip.gsub("\n", "\n  ")
  end

  # WebGPU で描く窓
  class Window
    attr_reader :width, :height, :format

    def initialize(title, w, h)
      WebGPU.device
      Gfx.open(title, w, h)
      @width = w
      @height = h
      @surface = Item.new("Surface", WebGPU.c("neo9_window", WebGPU.instance, Gfx.window.to_i))
      @format = WebGPU.c("neo9_format", @surface.id, WebGPU.adapter)
      @surface.configure(device: WebGPU.device, format: @format, usage: TextureUsage::RENDER_ATTACHMENT, width: w, height: h, present_mode: "fifo")
    end

    # このコマの絵。begin_render_pass の view に渡す
    def view
      s = "\0" * 12
      WebGPU.c("wgpuSurfaceGetCurrentTexture", @surface.id, s)
      WebGPU.made("Texture", s.unpack("L3")[1]).create_view
    end

    def present() @surface.present end
  end

  def self.window(title, w, h) @window = Window.new(title, w, h) end

  # Esc か × まで、毎コマくり返す。中で作ったもの (view や pass) は、コマの終わりに片づける
  def self.loop
    until Gfx.down(27) != 0
      @frame = []
      yield
      @window.present
      check
      made = @frame
      @frame = nil
      made.reverse_each { |x| x.release }
    end
    Gfx.close
  end
end
