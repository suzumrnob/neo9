# 組み立てで作られる (tools/rbapi.mjs)。lib/snd.h から
module Neo9
  API = {} unless const_defined?(:API)
  API["snd"] = "\n"
  API["snd"] << <<'END'
wave void wave(int, int)
vol void vol(int, double)
tone void tone(int, double, double)
play int play(const char*)
pcm void pcm(const float*, int, double)
left double left()
wait void wait()
stop void stop()
W_SQUARE 0
W_TRIANGLE 1
W_SAW 2
W_SINE 3
W_NOISE 4
W_PULSE 5
END
end
