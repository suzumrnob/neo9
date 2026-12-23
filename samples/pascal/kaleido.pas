program Kaleido;
{ 万華鏡。マウスで模様が変わる。Esc で終わり }
{$I gfx.inc}
var i, k, n: integer;  t, a, r, x, y, mx, my: real;
begin
  n := gfx_open('Pascal の万華鏡', 500, 500);
  while gfx_down(K_ESC) = 0 do begin
    t := gfx_time / 1000;
    mx := gfx_mousex / 500 + 0.5;  my := gfx_mousey / 500 + 0.5;
    gfx_alpha(40);  gfx_color($0C1020);  gfx_bar(0, 0, 500, 500);  { 前の絵を少しずつ消す }
    gfx_alpha(200);
    for k := 0 to 11 do
      for i := 1 to 14 do begin
        a := k * Pi / 6 + sin(t * 0.7 + i * 0.3 * mx) * 0.6;
        if odd(k) then a := -a;
        r := i * 17 * (0.8 + 0.2 * sin(t * 2 + i * my));
        x := 250 + r * cos(a);  y := 250 + r * sin(a);
        gfx_color(gfx_hsv(i * 24 + t * 60, 0.7, 1));
        gfx_disc(x, y, 3 + 2 * sin(t * 3 + i))
      end;
    gfx_show
  end;
  gfx_close
end.
