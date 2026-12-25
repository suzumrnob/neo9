# mruby build プログラム.rb [-o 名前]
# require しているファイルをたどり、mruby 本体と合わせて 1 つの命令にする。もらった人に mruby は要らない
module Neo9
  class Build
    def initialize
      @files = {}     # もとの場所 => 中身
      @names = []     # [読むファイル, require の種類, 書いた名前, もとの場所]
    end

    def stop(text)
      $stderr.puts "mruby build: " + text
      exit 1
    end

    def options
      out = main = nil
      a = ARGV.dup
      while x = a.shift
        if x == "-o" then out = a.shift || usage
        elsif x.start_with?("-") || main then usage
        else main = x
        end
      end
      usage unless main
      stop "#{main} がありません\n  つづりと、今いる場所を確かめてください (dir で一覧、pd で今の場所)" unless File.file?(main)
      out ||= File.basename(main, ".rb")
      stop "#{out} は、もとのファイルと同じ名前です\n  -o で別の名前を付けてください" if File.expand_path(out) == File.expand_path(main)
      stop "#{out}: 命令の名前に .rb は付けられません\n  例: mruby build #{main} -o #{File.basename(out, ".rb")}" if out.end_with?(".rb")
      [main, out]
    end

    def usage
      $stderr.puts "使い方: mruby build プログラム.rb [-o 名前]\n  require したファイルごと、1 つの命令にまとめます (help mruby)"
      exit 1
    end

    # 行の始めの require "名前" を拾う。[種類, 名前]。名前が決まっていない書き方なら [種類, nil]
    def scan(line)
      s = line.strip
      kind = ["require_relative", "require", "load"].find { |k| s.start_with?(k + " ") || s.start_with?(k + "(") }
      return unless kind
      s = s[kind.size..-1].strip
      s = s[1..-1].strip if s.start_with?("(")
      q = s[0]
      fin = (q == '"' || q == "'") && s.index(q, 1)
      name = fin && s[1...fin]
      [kind, name && !name.include?('#{') ? name : nil]
    end

    def add(path)
      return if @files.key?(path)
      @files[path] = src = File.read(path)
      no = 0
      src.each_line do |line|
        no += 1
        break if line.chomp == "__END__"
        kind, name = scan(line)
        next unless kind
        at = "#{Neo9.short(path)}:#{no}: #{kind}"
        unless name
          $stderr.puts "#{at} の名前が文字列でないので、入れていません\n  入れるには  #{kind} \"名前\"  と書いてください"
          next
        end
        begin
          to = Neo9.find(kind == "require_relative" ? File.expand_path(name, File.dirname(path)) : name)
          @names << [path, kind, name, to]
          add(to)
        rescue LoadError => e
          hint = Neo9.hint(e)
          $stderr.puts "#{at} \"#{name}\" が見つからないので、入れていません\n  このままだと、動かしたときにこの行で止まります\n" + hint.split("\n").map { |l| "  " + l }.join("\n")
        end
      end
    end

    # 中での名前: 部品の置き場にあるものはそのまま、ほかは、共通のディレクトリーから下
    def rename
      own = @files.keys.reject { |f| $LOAD_PATH.any? { |d| f.start_with?(d + "/") } }
      top = own.map { |f| File.dirname(f).split("/") }.inject { |a, b| a.take(a.zip(b).take_while { |x, y| x == y }.size) }.join("/") + "/"
      @key = {}
      @files.each_key { |f| @key[f] = own.include?(f) ? f[top.size..-1] : f }
    end

    def leb(n)
      s = []
      while n > 127
        s << (n & 127 | 128)
        n >>= 7
      end
      (s << n).pack("C*")
    end

    def run
      main, out = options
      path = File.expand_path(main)
      add(path)
      rename
      list = [@key[path], @files.size.to_s]
      @files.each { |f, src| list << @key[f] << Neo9.compile(src, @key[f]) }
      @names.each { |from, kind, name, to| list << (kind == "require_relative" ? "#{@key[from]}|#{name}" : name) << @key[to] }
      body = [list.size].pack("V") + list.map { |s| [s.bytesize].pack("V") + s }.join
      data = "\x05mruby" + body + [body.bytesize].pack("V") + "MRBX"
      size = Neo9.write_module(out, Neo9.self_module + "\0" + leb(data.bytesize) + data)
      puts "#{out} を作りました (#{(size / 1048576.0).round(1)} MB、.rb は #{@files.size} 個)"
      puts "  動かす: #{out}    配る: help mruby"
    end
  end
end

begin
  Neo9::Build.new.run
rescue SyntaxError => e
  $stderr.puts "mruby build: #{e.message}\n  " + Neo9.hint(e).split("\n").join("\n  ")
  exit 1
end
