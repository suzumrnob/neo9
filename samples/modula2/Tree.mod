MODULE Tree;
(* 風にゆれる木。マウスの左右で風の強さが変わる。Esc で終わり *)
IMPORT Gfx;
FROM MathLib0 IMPORT sin, cos;
VAR r: INTEGER; t, wind: REAL;

PROCEDURE Branch(x, y, angle, len, width: REAL; n: CARDINAL);
VAR x2, y2, sway: REAL;
BEGIN
  sway := sin(t * 1.7 + x * 0.012) * wind * 0.05;
  angle := angle + sway;
  x2 := x + len * sin(angle);  y2 := y - len * cos(angle);
  Gfx.Pen(width);
  IF n > 3 THEN Gfx.Color(7031357) ELSE Gfx.Color(Gfx.Hsv(95.0 + 20.0 * sway * 8.0, 0.6, 0.75)) END;
  Gfx.Line(x, y, x2, y2);
  IF n > 0 THEN
    Branch(x2, y2, angle - 0.42, len * 0.76, width * 0.7, n - 1);
    Branch(x2, y2, angle + 0.36, len * 0.78, width * 0.7, n - 1)
  END
END Branch;

BEGIN
  r := Gfx.Open("Modula-2 の木", 560, 440);
  WHILE Gfx.Down(Gfx.KESC) = 0 DO
    t := Gfx.Time() / 1000.0;
    wind := FLOAT(Gfx.Mousex() + 40) / 200.0;
    Gfx.Grad(0, 0, 560, 440, 9031664, 15923696);
    Gfx.Color(8961621);  Gfx.Ellipse(280, 450, 420, 50);
    Branch(280.0, 405.0, 0.0, 88.0, 14.0, 11);
    Gfx.Show
  END;
  Gfx.Close
END Tree.
