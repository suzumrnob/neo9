# Qt: ボタンや入力らんのある窓のアプリ。本物の Qt 6 を使う (先に pkg qt)
#   名前は Qt の説明書と同じで、頭の Q を Qt:: にする:  QPushButton は Qt::PushButton
#   属性は代入で、関数はそのまま。windowTitle は window_title とも書ける
#     app = Qt::Application.new
#     button = Qt::PushButton.new("押す")
#     button.connect(:clicked) { button.text = "押した" }
#     button.show
#     app.exec
require "fiddle/import"

module Qt
  module Lib
    extend Fiddle::Importer
    def self.open
      return if @ready
      begin
        dlload "qtlib"
        ["fn qt_open() -> i32", "fn qt_begin(op: const u8[:])", "fn qt_arg(s: const u8[:])", "fn qt_send() -> i32", "fn qt_next() -> i32",
         "fn qt_len() -> i32", "fn qt_copy(out: u8[:])"].each { |x| extern x }
        bad = qt_open < 0
      rescue Fiddle::DLError
        bad = true
      end
      raise "Qt が入っていません。先に  pkg qt  で入れてください (約 22 MB)" if bad
      @ready = true
    end

    def self.value
      n = qt_len
      return "" if n == 0
      s = "\0" * n
      qt_copy(s)
      s
    end

    # 頼んで、答えを Ruby の値にする
    def self.ask(op, *args)
      open
      qt_begin(op)
      args.each { |a| qt_arg(text(a)) }
      kind = qt_send
      raise "Qt の窓は、もう閉じています" if kind == 0
      decode(kind.chr, value)
    end

    def self.text(a)
      case a
      when Base then a.qt_id.to_s
      when true then "1"
      when false, nil then "0"
      when Array then a.join(",")
      else a.to_s
      end
    end

    def self.decode(kind, s)
      case kind
      when "b" then s == "1"
      when "i" then s.to_i
      when "d" then s.to_f
      when "s" then s
      when "o" then OBJECTS[s.to_i] || Base.wrap(s.to_i)
      when "!" then raise ArgumentError, "Qt: " + s
      end
    end
  end

  OBJECTS = {}
  HANDLERS = {}

  class Base
    attr_reader :qt_id

    def self.wrap(id)
      o = allocate
      o.qt_take(id)
      o
    end

    # 文字列は text (箱や窓なら題)、部品は親、名前付きは属性:  Qt::Label.new("名前", window, alignment: "AlignCenter")
    def initialize(*args, **props, &block)
      parent = args.find { |a| a.is_a?(Base) }
      text = args.find { |a| a.is_a?(String) }
      qt_take(Lib.ask("new", self.class.qt_name, parent || 0).qt_id)
      props[self.class.text_name] = text if text
      props.each { |k, v| __send__("#{k}=", v) }
      instance_eval(&block) if block
    end

    def qt_take(id)
      @qt_id = id
      OBJECTS[id] = self
    end

    def self.qt_name() "Q" + to_s.split("::")[-1] end
    def self.text_name() { "QGroupBox" => :title, "QWidget" => :windowTitle, "QMainWindow" => :windowTitle, "QDialog" => :windowTitle, "QProgressBar" => :format }[qt_name] || :text end

    # シグナルが来たら、ブロックを呼ぶ
    def connect(signal, &block)
      signal = Qt.camel(signal)
      Lib.ask("on", self, signal) unless HANDLERS.key?([@qt_id, signal])
      (HANDLERS[[@qt_id, signal]] ||= []) << block
      self
    end
    alias on connect

    def method_missing(name, *args)
      name = Qt.camel(name)
      return Lib.ask("set", self, name.chomp("="), args[0]) if name.end_with?("=")
      Lib.ask("call", self, name, *args)
    end

    # Ruby がもともと持つ名前。引数がなければ Qt のほうを呼ぶ
    %i[open exec format select].each do |n|
      define_method(n) { |*a| a.empty? ? Lib.ask("call", self, n.to_s) : super(*a) }
    end

    def respond_to_missing?(name, all = false) false end
    def show() Lib.ask("call", self, "show"); self end
    def close() Lib.ask("call", self, "close") end
    def display(v) Lib.ask("call", self, "display", v) end
    def inspect() "#<#{self.class} #{@qt_id}>" end
  end

  class Application
    def initialize(args = [], &block)
      Lib.open
      instance_eval(&block) if block
    end

    # 窓が全部閉じるまで、できごとを待って、connect のブロックを呼ぶ
    def exec
      while Lib.qt_next != 0
        id, signal, v = Lib.value.split("\0", 3)
        v = Lib.decode(v[0], v.byteslice(1, v.bytesize - 1))
        (HANDLERS[[id.to_i, signal]] || []).each { |b| b.arity == 0 ? b.call : b.call(v) }
      end
    end

    def quit() Lib.ask("quit") end
  end

  # たずねる窓
  module MessageBox
    def self.information(title, text) Lib.ask("ask", "information", title, text) end
    def self.warning(title, text) Lib.ask("ask", "warning", title, text) end
    def self.question(title, text) Lib.ask("ask", "question", title, text) end
  end
  module InputDialog
    def self.get_text(title, text, first = "") Lib.ask("ask", "getText", title, text, first) end
  end
  module FileDialog
    def self.get_open_file_name(title, dir = "", filter = "") Lib.ask("ask", "getOpenFileName", title, dir, filter) end
    def self.get_save_file_name(title, dir = "", filter = "") Lib.ask("ask", "getSaveFileName", title, dir, filter) end
  end

  def self.camel(name)
    a = name.to_s.split("_")
    a[0] + a[1..-1].map { |x| x[0].upcase + x[1..-1] }.join
  end

  # Qt::PushButton などは、初めて使うときに作る
  def self.const_missing(name) const_set(name, Class.new(Base)) end
end
