# neo9/clib: 見出しから作った一覧 (neo9/api/) を見て、呼ばれた関数だけをつなぐ。gfx.rb や sdl2.rb が使う
#   module SDL
#     extend Neo9::CLib
#     clib "SDL2", "SDL_"        # SDL.Init は SDL_Init、SDL::INIT_VIDEO は SDL_INIT_VIDEO
#   end
require "fiddle/import"

module Neo9
  PLAIN = Module.new

  module CLib
    def clib(name, func = "", const = func)
      @clib = name
      @func_prefix = func
      @const_prefix = const
      return if func != ""
      # open や load のように、Ruby がもともと持つ名前は method_missing に来ないので、先に作る
      API[name].split("\n").each do |line|
        n = line.split(" ")[0].to_s
        define_singleton_method(n) { |*a| clib_function(n).call(*a) } if line.include?("(") && PLAIN.respond_to?(n, true)
      end
    end

    # 一覧の中の行を探す
    def clib_line(name)
      text = API[@clib]
      at = text.index("\n#{name} ")
      at && text[at + name.size + 2...text.index("\n", at + 1)]
    end

    def clib_handle() @clib_handle ||= Fiddle::Handle.new(@clib) end

    def clib_function(name)
      full = [@func_prefix + name, name].find { |n| (l = clib_line(n)) && l.include?("(") }
      full && Fiddle::Function.new(clib_handle, Fiddle::Signature.new(clib_line(full)))
    end

    def respond_to_missing?(name, all = false) !!clib_function(name.to_s) end

    def method_missing(name, *args)
      f = clib_function(name.to_s)
      raise NoMethodError, "#{self} に #{name} はありません#{clib_near(name.to_s)}" unless f
      define_singleton_method(name) { |*a| f.call(*a) }
      f.call(*args)
    end

    def const_missing(name)
      line = clib_line(@const_prefix + name.to_s) || clib_line(name.to_s)
      raise NameError, "#{self} に定数 #{name} はありません#{clib_near(name.to_s)}" if !line || line.include?("(")
      const_set(name, line.to_i)
    end

    # 大文字と小文字だけがちがう名前を教える
    def clib_near(name)
      want = [@func_prefix + name, @const_prefix + name].map { |x| x.downcase }
      hit = API[@clib].split("\n").map { |l| l.split(" ")[0].to_s }.find { |n| want.include?(n.downcase) }
      hit ? "\n  もしかして #{hit.start_with?(@func_prefix) ? hit[@func_prefix.size..-1] : hit} ですか" : ""
    end
  end
end
