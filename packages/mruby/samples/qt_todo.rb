# 端末から: mruby /h0/PKG/mruby/samples/qt_todo.rb
# Qt: やることの表。書いて Enter で足し、しるしを付けて片づける。todo.txt に残る
# 先に  pkg qt  で Qt を入れておく。名前は Qt の説明書と同じ (QPushButton は Qt::PushButton)
require "qt"

FILE = "todo.txt"

app = Qt::Application.new
window = Qt::Widget.new("Ruby と Qt のやること")
rows = Qt::VBoxLayout.new(window)

top = Qt::HBoxLayout.new(rows)
entry = Qt::LineEdit.new(top, placeholder_text: "やることを書いて Enter")
add = Qt::PushButton.new("足す", top)
list = Qt::ListWidget.new(rows, font: "13")
bottom = Qt::HBoxLayout.new(rows)
count = Qt::Label.new(bottom)
bottom.add_stretch(1)
clean = Qt::PushButton.new("終わったものを消す", bottom)

items = -> { (0...list.count).map { |i| [list.is_checked(i), list.item_text(i)] } }
update = -> do
  all = items.call
  count.text = "残り #{all.count { |done, _| !done }} 件"
  File.open(FILE, "w") { |f| all.each { |done, text| f.puts "#{done ? "x" : "-"} #{text}" } }
end
append = ->(text, done) do
  list.add_item(text)
  list.set_checkable
  list.set_checked(list.count - 1, done)
end

if File.exist?(FILE)
  File.read(FILE).split("\n").each { |line| append.call(line[2..-1].to_s, line[0] == "x") }
else
  append.call("Ruby で Qt の窓を開く", true)
  append.call("ボタンを押してみる", false)
end
update.call

put = -> do
  text = entry.text.strip
  next if text.empty?
  append.call(text, false)
  entry.clear
end
entry.connect(:return_pressed, &put)
add.connect(:clicked, &put)
clean.connect(:clicked) do
  (list.count - 1).downto(0) { |i| list.remove_row(i) if list.is_checked(i) }
  update.call
end
list.connect(:item_changed) { update.call }

window.resize(380, 360)
window.show
app.exec
