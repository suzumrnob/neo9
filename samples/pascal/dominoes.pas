program Dominoes;
{ 倒れていくドミノ。Esc で終わり }
{$I g3.inc}
{$I gfx.inc}
const N = 60;
var i, k: integer;  t, a, r, x, z, f, ang: real;
begin
  k := g3_open('Pascal のドミノ', 800, 500);
  g3_sky($6FA8DC, $EAF2F8);
  while gfx_down(K_ESC) = 0 do begin
    t := gfx_time / 1000;
    g3_camera(9 * sin(t * 0.2), 6, 9 * cos(t * 0.2), 0, 0.2, 0);
    g3_color($D9CDB4);  g3_shine(0.1);  g3_floor(0, 0, 0, 30, 30);
    f := t * 12 - trunc(t * 12 / (N + 30)) * (N + 30);   { 倒れる波の先頭 }
    g3_shine(0.5);
    for i := 0 to N - 1 do begin
      a := i * 4.5 * Pi / N;  r := 2 + a * 0.32;
      x := r * cos(a);  z := r * sin(a);
      ang := (f - i) * 16;
      if ang < 0 then ang := 0;
      if ang > 64 then ang := 64;
      g3_push;
      g3_move(x, 0, z);
      g3_turn(-a * 180 / Pi, 0, 1, 0);
      g3_move(0, 0, 0.05);  g3_turn(ang, 1, 0, 0);
      g3_color(gfx_hsv(i * 6, 0.6, 0.95));
      g3_box(0, 0.5, -0.05, 0.5, 1, 0.1);
      g3_pop
    end;
    g3_show
  end;
  gfx_close
end.
