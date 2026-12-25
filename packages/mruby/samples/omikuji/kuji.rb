# run: mruby /h0/PKG/mruby/samples/omikuji/make.rb
# おみくじの中身。omikuji.rb が require_relative で読む
class Kuji
  LIST = {
    "大吉" => "思いついたことを、すぐ試してみましょう",
    "中吉" => "テストを 1 つ書くと、よいことがあります",
    "小吉" => "名前を付け直すと、すっきりします",
    "末吉" => "今日は早めに保存しましょう",
  }

  attr_reader :luck

  def initialize
    @luck = LIST.keys.sample
  end

  def advice
    LIST[@luck]
  end
end
