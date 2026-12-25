# テストを書く部品。  require "testing"
#
#   describe "add" do
#     it "two numbers" do
#       expect(add(2, 3)).to eq 5
#     end
#   end
#
# 書き方は RSpec (describe / it / expect)、結果の形は TAP (Test Anything Protocol) にならう。
# neo9 の Goose のテストと同じ書き方 (test、expect(x).to_equal(y)) もできる。
# ファイルは test/ に置き、1 つでは  mruby test/add.rb 、まとめては  prove  で動かす。
module Testing
  FILE = __FILE__

  class Failure < StandardError; end     # 合わなかった
  class Skip < StandardError; end        # skip が呼ばれた

  @count = @failed = 0
  class << self
    attr_reader :count, :failed

    def report(ok, name, more = "", notes = [])
      @count += 1
      @failed += 1 unless ok || more != ""
      puts "#{ok ? "ok" : "not ok"} #{@count} - #{name}#{more}"
      notes.each { |l| puts "#" + l }
    end

    # テストを書いたファイルの、合わなかった行
    def where(e)
      at = (e.backtrace || []).find { |l| !l.start_with?(FILE) && l.include?(".rb:") }
      return "   Failed." unless at
      f, line = at.split(":")
      "   Failed at #{File.basename(f)} line #{line}."
    end
  end

  # 確かめ方。how と want は、合わないときの expected: に出す文
  class Matcher
    attr_reader :how, :want, :got

    def initialize(how, want = nil, &check)
      @how, @want, @check = how, want, check
    end

    def matches?(x)
      @check.call(x, self)
    end

    def says(text)
      @got = text
    end

    def expected
      @want ? @how + @want.map { |v| v.inspect }.join(", ") : @how
    end
  end

  # be > 3 のような書き方
  class Be < Matcher
    def initialize
      super("truthy") { |x| x }
    end

    [:>, :<, :>=, :<=, :==].each do |op|
      define_method(op) { |v| Matcher.new("#{op} ", [v]) { |x| x.__send__(op, v) } }
    end
  end

  class Within
    def initialize(d)
      @d = d
    end

    def of(v)
      d = @d
      Matcher.new("within #{d} of ", [v]) { |x| (x - v).abs <= d }
    end
  end

  module Matchers
    def eq(v) Matcher.new("", [v]) { |x| x == v } end
    def eql(v) Matcher.new("eql ", [v]) { |x| x.eql?(v) } end
    def equal(v) Matcher.new("the same object as ", [v]) { |x| x.equal?(v) } end
    def be(*v) v.empty? ? Be.new : equal(v[0]) end
    def be_nil() eq(nil) end
    def be_truthy() Be.new end
    def be_falsey() Matcher.new("falsey") { |x| !x } end
    def be_within(d) Within.new(d) end
    def be_a(c) Matcher.new("a kind of #{c}") { |x| x.is_a?(c) } end
    def be_an(c) be_a(c) end
    def be_kind_of(c) be_a(c) end
    def start_with(v) Matcher.new("starting with ", [v]) { |x| x.start_with?(v) } end
    def end_with(v) Matcher.new("ending with ", [v]) { |x| x.end_with?(v) } end

    def include(*v)
      Matcher.new("containing ", v) { |x| v.all? { |i| x.include?(i) } }
    end

    def contain_exactly(*v)
      Matcher.new("exactly, in any order, ", v) do |x|
        rest = x.to_a.dup
        v.all? { |i| (n = rest.index(i)) && (rest.delete_at(n); true) } && rest.empty?
      end
    end

    def match_array(v) contain_exactly(*v) end

    def raise_error(c = StandardError, msg = nil)
      c, msg = StandardError, c if c.is_a?(String)
      Matcher.new("raise #{c}#{msg && " (#{msg})"}") do |x, m|
        m.says "nothing raised (例外は起きませんでした)"
        begin
          x.call
          false
        rescue Exception => e
          raise e if e.is_a?(SystemExit)
          m.says "#{e.class} (#{e.message})"
          e.is_a?(c) && (msg.nil? || e.message == msg)
        end
      end
    end

    # be_empty は empty? を確かめる
    def method_missing(name, *a)
      s = name.to_s
      return super unless s.start_with?("be_")
      q = s[3..-1] + "?"
      Matcher.new("#{q} to be true") { |x| x.__send__(q, *a) }
    end

    def respond_to_missing?(name, all = false)
      name.to_s.start_with?("be_") || super
    end
  end

  class Expectation
    def initialize(got)
      @got = got
    end

    def to(m = nil) check(m, true) end
    def not_to(m = nil) check(m, false) end
    def to_not(m = nil) check(m, false) end

    # Goose の testing と同じ名前
    def to_equal(v) to Matcher.new("", [v]) { |x| x == v } end
    def to_be_greater_than(v) to Matcher.new("> ", [v]) { |x| x > v } end
    def to_be_less_than(v) to Matcher.new("< ", [v]) { |x| x < v } end
    def to_contain(v) to Matcher.new("containing ", [v]) { |x| x.include?(v) } end
    def to_be_close_to(v, digits = 2) to Matcher.new("close to ", [v]) { |x| (x - v).abs < 0.5 / 10**digits } end

    private

    def check(m, want)
      raise ArgumentError, "to のあとに確かめ方がありません (例: expect(x).to eq 5)" unless m.is_a?(Matcher)
      return if !!m.matches?(@got) == want
      raise Failure, "         got: #{m.got || @got.inspect}\n    expected: #{"not " unless want}#{m.expected}"
    end
  end

  # describe 1 つがクラス 1 つ、it 1 つがその新しいオブジェクト 1 つ
  class Group
    include Matchers

    class << self
      attr_reader :path, :befores, :afters

      def open(name, parent)
        @path = parent ? parent.path + name.to_s + " " : ""
        @befores, @afters, @items = [], [], []
        self
      end

      def describe(name, &body)
        g = Class.new(self).open(name, self)
        g.class_eval(&body)
        equal?(Group) ? g.run : @items << g
      end
      alias context describe

      def it(name, &body)
        t = [name, body]
        equal?(Group) ? one(*t) : @items << t
      end
      alias test it
      alias specify it

      def xit(name, &body)
        it(name) { skip }
      end

      def before(_ = :each, &b) @befores << b end
      def after(_ = :each, &b) @afters << b end

      def let(name, &b)
        define_method(name) do
          @lets ||= {}
          @lets.key?(name) ? @lets[name] : @lets[name] = instance_eval(&b)
        end
      end

      def run
        @items.each { |i| i.is_a?(Array) ? one(*i) : i.run }
      end

      def chain
        c, r = self, []
        while c != Group
          r.unshift c
          c = c.superclass
        end
        r
      end

      def one(name, body)
        name = @path + name.to_s
        return Testing.report(false, name, " # TODO まだ中身がありません") unless body
        o, error = new, nil
        steps = chain.map { |c| c.befores }.flatten + [body]
        begin
          steps.each { |b| o.instance_eval(&b) }
        rescue SystemExit => e
          raise e
        rescue Exception => e
          error = e
        end
        chain.reverse.each do |c|
          c.afters.each do |b|
            begin
              o.instance_eval(&b)
            rescue StandardError => e
              error ||= e
            end
          end
        end
        case error
        when nil then Testing.report(true, name)
        when Skip then Testing.report(true, name, " # SKIP #{error.message}")
        when Failure then Testing.report(false, name, "", [Testing.where(error), *error.message.split("\n")])
        else
          hint = Neo9.hint(error)
          Testing.report(false, name, "", [Testing.where(error), "       error: #{error.message.split("\n").join(" ")} (#{error.class})", *(hint ? hint.split("\n").map { |l| "     " + l } : [])])
        end
      end
    end
    open("", nil)

    def expect(*v, &b)
      raise ArgumentError, "expect に調べる値がありません (例: expect(x).to eq 5)" if v.empty? && !b
      Expectation.new(b || v[0])
    end

    def skip(why = "")
      raise Skip, why
    end
  end
end

def self.describe(name, &b) Testing::Group.describe(name, &b) end
def self.context(name, &b) Testing::Group.describe(name, &b) end
def self.it(name, &b) Testing::Group.it(name, &b) end
def self.test(name, &b) Testing::Group.it(name, &b) end

# 最後に、いくつ試したかを書く。合わないテストがあれば、終了コードはその数
at_exit do
  unless $!
    puts "1..#{Testing.count}"
    exit [Testing.failed, 254].min if Testing.failed > 0
  end
end
