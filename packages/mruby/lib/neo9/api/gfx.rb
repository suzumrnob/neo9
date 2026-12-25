# 組み立てで作られる (tools/rbapi.mjs)。lib/gfx.h から
module Neo9
  API = {} unless const_defined?(:API)
  API["gfx"] = "\n"
  API["gfx"] << <<'END'
open int open(const char*, int, int)
close void close()
show void show()
flip void flip()
fps void fps(double)
width int width()
height int height()
clear void clear(int)
color void color(int)
alpha void alpha(int)
pen void pen(double)
smooth void smooth(int)
clip void clip(int, int, int, int)
pset void pset(double, double)
pget int pget(int, int)
line void line(double, double, double, double)
box void box(double, double, double, double)
bar void bar(double, double, double, double)
round void round(double, double, double, double, double)
grad void grad(double, double, double, double, int, int)
circle void circle(double, double, double)
disc void disc(double, double, double)
ellipse void ellipse(double, double, double, double)
arc void arc(double, double, double, double, double)
pie void pie(double, double, double, double, double)
tri void tri(double, double, double, double, double, double)
poly void poly(const double*, int)
polyline void polyline(const double*, int)
fill void fill(int, int)
font void font(double, int)
text void text(double, double, const char*)
textw double textw(const char*)
image int image(int, int)
load int load(const char*)
drop void drop(int)
imgw int imgw(int)
imgh int imgh(int)
target void target(int)
draw void draw(int, double, double)
sprite void sprite(int, double, double, double, double)
pixels unsigned * pixels()
rgb int rgb(int, int, int)
hsv int hsv(double, double, double)
mousex int mousex()
mousey int mousey()
mouseb int mouseb()
key int key()
down int down(int)
event int event(GEvent*)
wait int wait(GEvent*)
keepopen void keepopen(int)
time double time()
gl int gl(int)
window void * window()
overlay int overlay()
unit double unit()
EV_NONE 0
EV_KEY 1
EV_KEYUP 2
EV_CHAR 3
EV_MOVE 4
EV_DOWN 5
EV_UP 6
EV_WHEEL 7
EV_CLOSE 8
K_BS 8
K_TAB 9
K_ENTER 13
K_SHIFT 16
K_CTRL 17
K_ALT 18
K_ESC 27
K_SPACE 32
K_LEFT 37
K_UP 38
K_RIGHT 39
K_DOWN 40
F_NORMAL 0
F_BOLD 1
F_ITALIC 2
F_MONO 4
END
end
