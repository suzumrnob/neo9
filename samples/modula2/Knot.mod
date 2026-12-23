MODULE Knot;
(* 自分で作った形: 結び目。頂点と面を並べて 1 つの形にする。Esc で終わり *)
IMPORT Gfx, G3;
FROM MathLib0 IMPORT sin, cos, sqrt;
CONST N = 240; M = 16; Tau = 6.2831853;
VAR id, i, j, a, b, r: INTEGER; t: REAL;

PROCEDURE Curve(u: REAL; VAR x, y, z: REAL);
VAR q: REAL;
BEGIN
  q := 2.0 + cos(3.0 * u);
  x := q * cos(2.0 * u);  y := q * sin(2.0 * u);  z := 1.3 * sin(3.0 * u)
END Curve;

PROCEDURE Ring(u, v: REAL);
VAR x, y, z, x2, y2, z2, l, nx, ny, bx, by, bz, d: REAL; k: INTEGER;
BEGIN
  Curve(u, x, y, z);  Curve(u + 0.01, x2, y2, z2);
  x2 := x2 - x;  y2 := y2 - y;  z2 := z2 - z;
  l := sqrt(x2 * x2 + y2 * y2 + z2 * z2);  x2 := x2 / l;  y2 := y2 / l;  z2 := z2 / l;
  l := sqrt(x2 * x2 + y2 * y2);  nx := -y2 / l;  ny := x2 / l;
  bx := -z2 * ny;  by := z2 * nx;  bz := x2 * ny - y2 * nx;
  d := 0.42;
  k := G3.Vert(x + d * (cos(v) * nx + sin(v) * bx), y + d * (cos(v) * ny + sin(v) * by), z + d * sin(v) * bz, u, v)
END Ring;

BEGIN
  r := G3.Open("Modula-2 の結び目", 640, 480);
  id := G3.Mesh(0);
  FOR i := 0 TO N DO FOR j := 0 TO M DO Ring(FLOAT(i) * Tau / FLOAT(N), FLOAT(j) * Tau / FLOAT(M)) END END;
  FOR i := 0 TO N - 1 DO
    FOR j := 0 TO M - 1 DO
      a := i * (M + 1) + j;  b := a + M + 1;
      G3.Face(a, b, a + 1);  G3.Face(a + 1, b, b + 1)
    END
  END;
  G3.Sky(2107440, 6320256);
  G3.Camera(0.0, 0.0, 9.0, 0.0, 0.0, 0.0);
  WHILE Gfx.Down(Gfx.KESC) = 0 DO
    t := Gfx.Time() / 1000.0;
    G3.Turn(t * 30.0, 0.2, 1.0, 0.1);
    G3.Shine(0.8);
    G3.Color(Gfx.Hsv(t * 25.0, 0.55, 0.95));
    G3.Draw(id);
    G3.Show
  END;
  Gfx.Close
END Knot.
